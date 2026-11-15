// ▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄
// █              🛠️  KHAOS BATTLE BUDDIES — UNIFIED FIRMWARE CONFIGURATION  🛠️          █
// ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀
//
//  This is the ONLY tab most people need. Pick a creature, set your owner name, done.
//
//  EASIEST WAY: in VS Code pick the PlatformIO environment for your creature
//  (bottom bar: "env:gamma_game", "env:lil_boom", ...) and hit Upload. The environment
//  already chooses BUDDY_PROFILE for you, so you don't even need to edit this file.
//
//  Making a NEW creature? Copy profiles/_TEMPLATE_new_buddy.h, see README.md.
// ========================================================================================
#pragma once

// ----------------------------------------------------------------------------------------
// [ 1 ] WHICH CREATURE IS THIS?
// ----------------------------------------------------------------------------------------
// Profile IDs — every creature gets a number here and a file in profiles/.
#define PROFILE_GAMMA_GAME   1
#define PROFILE_LIL_BOOM     2
#define PROFILE_HIFI_HERO    3       // HI-FI HERO: haunted tape deck living in the SC Ghost Walkman (env:ghost_hybrid)
#define PROFILE_CUSTOM       99      // profiles/my_buddy.h (your own creature)

// platformio.ini sets this per environment. Only used if you build without one.
#ifndef BUDDY_PROFILE
  #define BUDDY_PROFILE  PROFILE_GAMMA_GAME
#endif

// ----------------------------------------------------------------------------------------
// [ 2 ] OWNER
// ----------------------------------------------------------------------------------------
// Leave empty ("") to use the profile's default owner (Gamma = HADES, Lil Boom = CHARON).
// Two creatures with the SAME owner are teammates on the handheld; different owners are
// rivals. Max 11 characters.
#define OWNER_NAME_OVERRIDE   ""

// ----------------------------------------------------------------------------------------
// [ 3 ] RULES
// ----------------------------------------------------------------------------------------
// 1 = Official rules: the Khaos Firewall rejects over-powered / sandbox packets.
// 0 = Sandbox: anything goes (only battles other sandbox buddies).
#define STRICT_FIREWALL           1

// ----------------------------------------------------------------------------------------
// [ 4 ] GLOBAL HARDWARE SWITCHES
// ----------------------------------------------------------------------------------------
#define ENABLE_PROCEDURAL_AUDIO   1      // 0 = silence the piezo buzzer completely
#define SERIAL_BAUD               115200

// Everything else (timings, debug, tuning) lives in Configuration_adv.h.
#include "Configuration_adv.h"
