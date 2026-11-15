// ========================================================================================
// ARCADE MODULE (FEATURE_ARCADE) :: games/sprites.h
// 1-bit XBM sprites for the cartridges (draw with u8g2.drawXBMP). Generated from ASCII art.
// ========================================================================================
#pragma once

// SPR_SHIP 7x5
//      #   
//     ###  
//    ##### 
//   #######
//   # # # #
#define SPR_SHIP_W 7
#define SPR_SHIP_H 5
static const unsigned char SPR_SHIP[] PROGMEM = { 0x08, 0x1C, 0x3E, 0x7F, 0x55 };

// SPR_UFO_A 8x6
//     ####  
//    ###### 
//   ## ## ##
//   ########
//    # ## # 
//   #      #
#define SPR_UFO_A_W 8
#define SPR_UFO_A_H 6
static const unsigned char SPR_UFO_A[] PROGMEM = { 0x3C, 0x7E, 0xDB, 0xFF, 0x5A, 0x81 };

// SPR_UFO_B 8x6
//     ####  
//    ###### 
//   ## ## ##
//   ########
//     #  #  
//    # ## # 
#define SPR_UFO_B_W 8
#define SPR_UFO_B_H 6
static const unsigned char SPR_UFO_B[] PROGMEM = { 0x3C, 0x7E, 0xDB, 0xFF, 0x24, 0x5A };

// SPR_HOUND_R1 8x6
//        ## 
//   #   ####
//   ########
//    ###### 
//    #    # 
//   #      #
#define SPR_HOUND_R1_W 8
#define SPR_HOUND_R1_H 6
static const unsigned char SPR_HOUND_R1[] PROGMEM = { 0x60, 0xF1, 0xFF, 0x7E, 0x42, 0x81 };

// SPR_HOUND_R2 8x6
//        ## 
//   #   ####
//   ########
//    ###### 
//     #  #  
//     #  #  
#define SPR_HOUND_R2_W 8
#define SPR_HOUND_R2_H 6
static const unsigned char SPR_HOUND_R2[] PROGMEM = { 0x60, 0xF1, 0xFF, 0x7E, 0x24, 0x24 };

// SPR_DRONE 7x6
//     ###  
//    ##### 
//   ## # ##
//   #######
//   #######
//   # # # #
#define SPR_DRONE_W 7
#define SPR_DRONE_H 6
static const unsigned char SPR_DRONE[] PROGMEM = { 0x1C, 0x3E, 0x6B, 0x7F, 0x7F, 0x55 };

// SPR_COMMANDO_1 5x7
//    ### 
//    # # 
//    ### 
//   #####
//    ### 
//    # # 
//   #   #
#define SPR_COMMANDO_1_W 5
#define SPR_COMMANDO_1_H 7
static const unsigned char SPR_COMMANDO_1[] PROGMEM = { 0x0E, 0x0A, 0x0E, 0x1F, 0x0E, 0x0A, 0x11 };

// SPR_COMMANDO_2 5x7
//    ### 
//    # # 
//    ### 
//   #####
//    ### 
//    # # 
//    # # 
#define SPR_COMMANDO_2_W 5
#define SPR_COMMANDO_2_H 7
static const unsigned char SPR_COMMANDO_2[] PROGMEM = { 0x0E, 0x0A, 0x0E, 0x1F, 0x0E, 0x0A, 0x0A };

// SPR_HEART 5x5
//    # # 
//   #####
//   #####
//    ### 
//     #  
#define SPR_HEART_W 5
#define SPR_HEART_H 5
static const unsigned char SPR_HEART[] PROGMEM = { 0x0A, 0x1F, 0x1F, 0x0E, 0x04 };

// SPR_RAPTOR 16x16
//       #####       
//      #######      
//     ## ######     
//    ##########     
//   #####  ####     
//   # # #  #####    
//           ######  
//          #########
//         ######## #
//         #######   
//        ## ####    
//       ##  #  #    
//           #  #    
//           #  #    
//          ## ##    
//         ## ##     
#define SPR_RAPTOR_W 16
#define SPR_RAPTOR_H 16
static const unsigned char SPR_RAPTOR[] PROGMEM = { 0xF0, 0x01, 0xF8, 0x03, 0xEC, 0x07, 0xFE, 0x07, 0x9F, 0x07, 0x95, 0x0F, 0x00, 0x3F, 0x80, 0xFF, 0xC0, 0xBF, 0xC0, 0x1F, 0x60, 0x0F, 0x30, 0x09, 0x00, 0x09, 0x00, 0x09, 0x80, 0x0D, 0xC0, 0x06 };

// SPR_WEREWOLF 16x16
//     # #           
//     ####          
//    # ####         
//   #######         
//    # # ###        
//         ####      
//        #######    
//       ##########  
//      ### ###### ##
//     ##  #######   
//     #   #######   
//        ###  ###   
//        ##    ##   
//       ##     ##   
//      ##     ##    
//     ###    ###    
#define SPR_WEREWOLF_W 16
#define SPR_WEREWOLF_H 16
static const unsigned char SPR_WEREWOLF[] PROGMEM = { 0x14, 0x00, 0x3C, 0x00, 0x7A, 0x00, 0x7F, 0x00, 0xEA, 0x00, 0xC0, 0x03, 0xE0, 0x0F, 0xF0, 0x3F, 0xB8, 0xDF, 0xCC, 0x1F, 0xC4, 0x1F, 0xE0, 0x1C, 0x60, 0x18, 0x30, 0x18, 0x18, 0x0C, 0x1C, 0x0E };

// SPR_GLITCHBUG 16x16
//      #        #   
//       #      #    
//        ######     
//       ########    
//       # #### #    
//   #  ##########  #
//    # ## #  # ## # 
//     ############  
//   # ############ #
//    # ########## # 
//      ## #### ##   
//     # ######## #  
//    #   ######   # 
//   #    # ## #    #
//        #    #     
//                   
#define SPR_GLITCHBUG_W 16
#define SPR_GLITCHBUG_H 16
static const unsigned char SPR_GLITCHBUG[] PROGMEM = { 0x08, 0x10, 0x10, 0x08, 0xE0, 0x07, 0xF0, 0x0F, 0xD0, 0x0B, 0xF9, 0x9F, 0x5A, 0x5A, 0xFC, 0x3F, 0xFD, 0xBF, 0xFA, 0x5F, 0xD8, 0x1B, 0xF4, 0x2F, 0xE2, 0x47, 0xA1, 0x85, 0x20, 0x04, 0x00, 0x00 };

// SPR_GAMMA 16x16
//    ############## 
//   #              #
//   # ############ #
//   # #          # #
//   # # ##    ## # #
//   # #  #    #  # #
//   # #          # #
//   # #   ####   # #
//   # #      ##  # #
//   # ############ #
//   #              #
//   #  #       ##  #
//   # ###     #  # #
//   #  #       ##  #
//   #              #
//    ############## 
#define SPR_GAMMA_W 16
#define SPR_GAMMA_H 16
static const unsigned char SPR_GAMMA[] PROGMEM = { 0xFE, 0x7F, 0x01, 0x80, 0xFD, 0xBF, 0x05, 0xA0, 0x35, 0xAC, 0x25, 0xA4, 0x05, 0xA0, 0xC5, 0xA3, 0x05, 0xA6, 0xFD, 0xBF, 0x01, 0x80, 0x09, 0x98, 0x1D, 0xA4, 0x09, 0x98, 0x01, 0x80, 0xFE, 0x7F };

// SPR_HOUND_L1 8x6
//    ##     
//   ####   #
//   ########
//    ###### 
//    #    # 
//   #      #
#define SPR_HOUND_L1_W 8
#define SPR_HOUND_L1_H 6
static const unsigned char SPR_HOUND_L1[] PROGMEM = { 0x06, 0x8F, 0xFF, 0x7E, 0x42, 0x81 };

// SPR_HOUND_L2 8x6
//    ##     
//   ####   #
//   ########
//    ###### 
//     #  #  
//     #  #  
#define SPR_HOUND_L2_W 8
#define SPR_HOUND_L2_H 6
static const unsigned char SPR_HOUND_L2[] PROGMEM = { 0x06, 0x8F, 0xFF, 0x7E, 0x24, 0x24 };
