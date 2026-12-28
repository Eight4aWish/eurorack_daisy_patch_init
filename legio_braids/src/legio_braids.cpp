// SPDX-License-Identifier: MIT
// Copyright (c) 2026 David Baghurst
//
// Braids on the Noise Engineering Legio: the board half.
//
// Noise Engineering's open-legio board (deps/open-legio, MIT) runs a DSP struct:
// control() once a block, then operator() once a frame. This one hands each block's
// controls to engine.cpp, which renders the whole block at once, as Braids is
// written to, and plays it out a frame at a time. In L is gathered a frame at a
// time too, and its mean is the next block's FM, once a block as on Braids. Built
// with open-legio's own flags; engine.cpp is built with Joy's (see engine.h).

#include "hardware/legio_brd.h"
#include <mcu/stm/h750/mcu_h750_sram_flash.h>

#include "legio_inp.h"
#include "legio_out.h"
#include <numerus/color.h>

#include <array>
#include <cstdint>

#include "engine.h"

namespace legio
{
	struct vi_braids
	{
		using stereo = std::array<float, 2>;

		struct controls
		{
			legio_inp in = {};

			constexpr controls() = default;
			constexpr controls(const legio_inp& vi) : in(vi) {}
		};

		using ctl_t = controls;

		// Braids' own rate and block: its tables are worked out for 96 kHz.
		constexpr static uint32_t		RATE		= 96000;
		constexpr static uint32_t		FRAME_COUNT = braids_legio::kBlockSize;
		constexpr static numerus::color COLOR_LEFT	= {0xFF, 0xFF, 0xFF};   // ANALOG's white
		constexpr static numerus::color COLOR_RIGHT = {0xFF, 0x60, 0x00};   // its first model's orange
		constexpr static bool			ENC_ACCEL	= false;

		std::array<float, FRAME_COUNT> out	= {};
		uint32_t					   next = 0;
		float						   fmSum = 0.0f;   // In L over this block

		template <class alloc_t>
		void set_frame_rate(float fps, alloc_t*);

		legio_out control(const controls& ctl);

		stereo operator()(stereo in)
		{
			fmSum += in[0];
			const uint32_t i = next < FRAME_COUNT ? next : FRAME_COUNT - 1;
			next += 1;
			return {out[i], out[i]};
		}
	};

	using board_t = lac::legio_brd<vi_braids, vi_braids::RATE>;

	template <class alloc_t>
	void vi_braids::set_frame_rate(float fps, alloc_t*)
	{ braids_legio::init(fps); }

	inline legio_out vi_braids::control(const controls& ctl)
	{
		// The encoder's clicks, which legio_inp doesn't carry (see legio_chaos).
		const int32_t detents = (int32_t)board_t::that->hui.enc.motion_detent;

		braids_legio::Panel p;
		p.k1	  = ctl.in.k1;
		p.k2	  = ctl.in.k2;
		p.voct	  = ctl.in.fp;
		p.fm	  = fmSum * (1.0f / (float)FRAME_COUNT);
		p.swl	  = ctl.in.swl;
		p.swr	  = ctl.in.swr;
		p.detents = detents;
		p.press	  = ctl.in.encs_trig;
		p.gate	  = ctl.in.sync_gate;
		fmSum	  = 0.0f;

		const braids_legio::Leds l = braids_legio::block(p, out.data(), (int)FRAME_COUNT);
		next					   = 0;

		return legio_out{numerus::color{l.left.r, l.left.g, l.left.b}, numerus::color{l.right.r, l.right.g, l.right.b}};
	}
} // namespace legio

int main()
{ return lac::legio_main<legio::vi_braids, legio::vi_braids::RATE>(); }
