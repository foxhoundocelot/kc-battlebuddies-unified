// ========================================================================================
// MASTER LIST :: master/sounds.h
// The procedural sound library (piezo tones + the board's haptics). Every creature can
// play every sound; IDs live in master/sound_ids.h.
// The core calls the sfx_* names directly; profiles use SoundIDs (reactions, idles).
// ========================================================================================
#pragma once

// ---- Core battle set ----
void sfx_ibm_boot()      { playTone(2000, 100); asyncWait(50); playTone(1000, 100); }
void sfx_happy_chitter() { for (int i = 0; i < 6; i++) { playTone(random(1500, 3000), 25); asyncWait(10); } }
void sfx_angry_chitter() { for (int i = 0; i < 5; i++) { playTone(random(120, 350), 35); asyncWait(10); } }
void sfx_attack_laser()  { for (int i = 2500; i > 500; i -= 200) playTone(i, 12); }
void sfx_damage_hit()    { executeCoinVibration(100); }
void sfx_victory_smug()  { playTone(880, 100); asyncWait(10); playTone(988, 100); asyncWait(10); playTone(1046, 100); asyncWait(10);
                           playTone(1318, 250); asyncWait(10); playTone(1046, 100); asyncWait(10); playTone(1318, 300); asyncWait(50); }
void sfx_death_cry()     { for (int i = 1800; i > 100; i -= 45) { playToneWithTaptic(i, 25); asyncWait(5); } playToneWithTaptic(60, 600); }
void sfx_heal()          { playTone(600, 80); asyncWait(10); playTone(900, 80); asyncWait(10); playTone(1200, 150); }

// ---- Machine idle set ----
void sfx_modem_connect() {
    for (int i = 0; i < 20; i++) playTone((i % 2 == 0) ? 2400 : 2800, 20);
    asyncWait(50); playTone(600, 200); asyncWait(100); playTone(400, 200); asyncWait(100);
    for (int i = 0; i < 40; i++) playTone(random(800, 4000), 10);
    playTone(3000, 150);
}
void sfx_hdd_grind() {
    coinOn();
    for (int i = 0; i < 15; i++) {
        if (random(0, 2) == 0) executeTapticClick(random(10, 25));
        playTone(random(80, 200), random(5, 15));
        asyncWait(random(5, 30));
    }
    coinBrakeOff(40);
}
void sfx_data_stream() { for (int i = 0; i < 12; i++) { if (i % 2 == 0) executeTapticClick(12); playTone(random(2000, 5000), 8); asyncWait(4); } }
void sfx_idle_happy()  { playTone(1200, 40); asyncWait(10); playTone(1800, 40); asyncWait(10); playTone(2400, 80); asyncWait(20); }
void sfx_idle_angry()  { playTone(200, 100); asyncWait(20); playTone(150, 150); asyncWait(20); }
void sfx_idle_scan()   { playTone(3500, 30); asyncWait(10); playTone(4000, 20); asyncWait(80); }

// ---- Animal set ----
void sfx_dog_bark() {
    startHardwareTone(random(700, 900));   executeTapticClick(30); stopHardwareTone(); asyncWait(40);
    startHardwareTone(random(1100, 1300)); executeTapticClick(50); stopHardwareTone();
    if (random(0, 2)) { asyncWait(20); startHardwareTone(random(700, 900)); executeTapticClick(30); stopHardwareTone(); }
}
void sfx_dog_growl() {
    coinOn();
    int n = random(15, 30);
    for (int i = 0; i < n; i++) { playTone(random(60, 120), random(10, 20)); asyncWait(random(5, 15)); }
    coinBrakeOff(20);
}
void sfx_dog_whine()    { for (int i = 1200; i > 700; i -= 25) { playTone(i, 15); asyncWait(2); } }
void sfx_bird_tweet()   { for (int n = 0; n < 2; n++) { for (int f = 2600; f < 4200; f += 160) playTone(f, 6); asyncWait(60); } }
void sfx_bunny_squeak() { playTone(3200, 25); asyncWait(15); playTone(3600, 35); }
void sfx_wolf_howl()    { for (int f = 400; f < 900; f += 10) playTone(f, 12); for (int f = 900; f > 500; f -= 5) playTone(f, 10); }
void sfx_purr()         { for (int i = 0; i < 8; i++) { executeTapticClick(40); asyncWait(60); } }

void playSfx(SoundID id) {
    switch (id) {
        case SFX_BOOT:         sfx_ibm_boot(); break;
        case SFX_HAPPY:        sfx_happy_chitter(); break;
        case SFX_ANGRY:        sfx_angry_chitter(); break;
        case SFX_LASER:        sfx_attack_laser(); break;
        case SFX_HIT:          sfx_damage_hit(); break;
        case SFX_VICTORY:      sfx_victory_smug(); break;
        case SFX_DEATH:        sfx_death_cry(); break;
        case SFX_HEAL:         sfx_heal(); break;
        case SFX_CHIRP_HI:     triggerBuzzerChirp(2400, 60); break;
        case SFX_CHIRP_MID:    triggerBuzzerChirp(1600, 40); break;
        case SFX_CHIRP_LOW:    triggerBuzzerChirp(600, 60); break;
        case SFX_MODEM:        sfx_modem_connect(); break;
        case SFX_HDD_GRIND:    sfx_hdd_grind(); break;
        case SFX_DATA_STREAM:  sfx_data_stream(); break;
        case SFX_IDLE_HAPPY:   sfx_idle_happy(); break;
        case SFX_IDLE_ANGRY:   sfx_idle_angry(); break;
        case SFX_IDLE_SCAN:    sfx_idle_scan(); break;
        case SFX_DOG_BARK:     sfx_dog_bark(); break;
        case SFX_DOG_GROWL:    sfx_dog_growl(); break;
        case SFX_DOG_WHINE:    sfx_dog_whine(); break;
        case SFX_BIRD_TWEET:   sfx_bird_tweet(); break;
        case SFX_BUNNY_SQUEAK: sfx_bunny_squeak(); break;
        case SFX_WOLF_HOWL:    sfx_wolf_howl(); break;
        case SFX_PURR:         sfx_purr(); break;
        default: break;
    }
}
