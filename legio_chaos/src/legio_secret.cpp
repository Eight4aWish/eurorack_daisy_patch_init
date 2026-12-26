// SPDX-License-Identifier: MIT
// Copyright (c) 2026 David Baghurst
//
// Secret on the Noise Engineering Legio: the board half.
//
// Noise Engineering's open-legio board (deps/open-legio, MIT) runs a DSP struct:
// control() once a block, then operator() once a frame. This one hands each block's
// controls to engine.cpp, which renders the whole block at once, as chaos_core's
// Voice is written to, and plays it out a frame at a time. Built with open-legio's
// own flags; engine.cpp is built with the Alchemy Lab's (see engine.h).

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
	struct vi_secret
	{
		using stereo = std::array<float, 2>;

		struct controls
		{
			legio_inp in = {};

			constexpr controls() = default;
			constexpr controls(const legio_inp& vi) : in(vi) {}
		};

		using ctl_t = controls;

		// 48 kHz in blocks of 24, the Alchemy Lab's: chaos_core's step caps and the
		// load governor were set there, on the same H750 at 480 MHz.
		constexpr static uint32_t		RATE		= 48000;
		constexpr static uint32_t		FRAME_COUNT = 24;
		constexpr static numerus::color COLOR_LEFT	= {0xFF, 0x60, 0x00};   // Rossler's orange
		constexpr static numerus::color COLOR_RIGHT = {0x00, 0x00, 0x00};
		constexpr static bool			ENC_ACCEL	= false;

		std::array<float, FRAME_COUNT> left	 = {};
		std::array<float, FRAME_COUNT> right = {};
		uint32_t					   next	 = 0;

		template <class alloc_t>
		void set_frame_rate(float fps, alloc_t*);

		legio_out control(const controls& ctl);

		stereo operator()(stereo)
		{
			const uint32_t i = next < FRAME_COUNT ? next : FRAME_COUNT - 1;
			next += 1;
			return {left[i], right[i]};
		}
	};

	using board_t = lac::legio_brd<vi_secret, vi_secret::RATE>;

	template <class alloc_t>
	void vi_secret::set_frame_rate(float fps, alloc_t*)
	{ secret_legio::init(fps, (float)board_t::mcu_t::SYS_CLK_HZ); }

	inline legio_out vi_secret::control(const controls& ctl)
	{
		// The encoder's clicks, which legio_inp doesn't carry: it has the board's
		// saved tuning and a 0-1 position, both of which stop at their ends, and a
		// bank of models has to wrap. The board read them for this block just now.
		const int32_t detents = (int32_t)board_t::that->hui.enc.motion_detent;

		secret_legio::Panel p;
		p.k1	  = ctl.in.k1;
		p.k2	  = ctl.in.k2;
		p.voct	  = ctl.in.fp;
		p.swl	  = ctl.in.swl;
		p.swr	  = ctl.in.swr;
		p.detents = detents;
		p.press	  = ctl.in.encs_trig;
		p.gate	  = ctl.in.sync_gate;

		const secret_legio::Leds l = secret_legio::block(p, left.data(), right.data(), (int)FRAME_COUNT);
		next					   = 0;

		return legio_out{numerus::color{l.left.r, l.left.g, l.left.b}, numerus::color{l.right.r, l.right.g, l.right.b}};
	}
} // namespace legio

int main()
{ return lac::legio_main<legio::vi_secret, legio::vi_secret::RATE>(); }
