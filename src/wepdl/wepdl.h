// =====================================================================================================================
//    wepdl — Waveshare Electronic Paper Display Library (UART e-paper modules, e.g. 4.3" 800x600)
//
//    Original author  :  Tadeusz Miszczyk (tadeusz.miszczyk[at]gmail.com)
//    Upstream         :  https://github.com/8tm/wepdl
//    License          :  GNU General Public License v3.0 (see LICENSE in this folder)
//
//    Modified for MeghPatra (see README.md in this folder for the full list of changes):
//      - talks to the display over hardware Serial (UART0) instead of SoftwareSerial
//      - drawLine() draws thick lines without gaps, in any direction
// =====================================================================================================================
#ifndef    WEPDL_H
#define    WEPDL_H

#include <Arduino.h>

// Memory
#define    FLASH          0
#define    MICROSD        1

// Screen rotation
#define    HORIZONTAL     0
#define    VERTICAL       1

// Languages
#define    ENGLISH        0x1E
#define    CHINESE        0x1F

// Font sizes (English glyphs are half as wide as they are tall: 16x32, 24x48, 32x64)
#define    SIZE32         0x01
#define    SIZE48         0x02
#define    SIZE64         0x03

// Colors
#define    BLACK          0x00
#define    DARK           0x01
#define    LIGHT          0x02
#define    WHITE          0x03

//----------------------------------------------------------------------------------------------------------------------
class wepdl
{
    private :
            uint8_t             _wake_up,
                                _reset;

            unsigned char       _global_color,
                                _global_background_color,
                                _cmd_buff[512];

            const unsigned char _cmd_handshake[8] = { 0xA5, 0x00, 0x09, 0x00, 0xCC, 0x33, 0xC3, 0x3C },
                                _cmd_read_baud[8] = { 0xA5, 0x00, 0x09, 0x02, 0xCC, 0x33, 0xC3, 0x3C },
                                _cmd_stopmode[8]  = { 0xA5, 0x00, 0x09, 0x08, 0xCC, 0x33, 0xC3, 0x3C },
                                _cmd_update[8]    = { 0xA5, 0x00, 0x09, 0x0A, 0xCC, 0x33, 0xC3, 0x3C },
                                _cmd_load_font[8] = { 0xA5, 0x00, 0x09, 0x0E, 0xCC, 0x33, 0xC3, 0x3C },
                                _cmd_load_pic[8]  = { 0xA5, 0x00, 0x09, 0x0F, 0xCC, 0x33, 0xC3, 0x3C };

            void _putchars       ( const unsigned char * ptr, int n);
            unsigned char _verify( const void * ptr, int n);

    public :
            // rx / tx are kept for API compatibility with upstream; hardware Serial is always used.
            wepdl                ( uint8_t rx,
                                   uint8_t tx,
                                   uint8_t wake_up,
                                   uint8_t reset );

            // ------------- D E V I C E -------------------------------------------------------------------------------------------
            void initialize      ( void );
            void goSleep         ( void );
            void handShake       ( void );
            void reset           ( void );
            void wakeUp          ( void );
            void readBaud        ( void );

            // ------------- S C R E E N -------------------------------------------------------------------------------------------
            void clearScreen     ( void );
            void rotateScreen    ( unsigned char mode );
            void updateScreen    ( void );

            // ------------- S E T -------------------------------------------------------------------------------------------------
            void setBaud         ( long baud );
            void setColor        ( unsigned char color,
                                   unsigned char background_color,
                                   bool global_color = true );

            void setFont         ( unsigned char font,
                                   unsigned char language = ENGLISH );

            void setMemory       ( unsigned char mode );

            // ------------- D I S P L A Y -----------------------------------------------------------------------------------------
            void displayBitmap   ( int x,
                                   int y,
                                   const void * p );

            void displayCharacter( int x,
                                   int y,
                                   unsigned char ch );

            void displayText     ( int x,
                                   int y,
                                   const void * p );

            // ------------- S T O R A G E -----------------------------------------------------------------------------------------
            void Picture         ( void );   // import pictures from microSD into flash
            void FontLoad        ( void );   // import fonts from microSD into flash

            // ------------- D R A W -----------------------------------------------------------------------------------------------
            void drawPixel       ( int x,
                                   int y );

            // Thick lines are built from `thickness` parallel 1 px lines, centred on the requested line.
            void drawLine        ( int A_x,
                                   int A_y,
                                   int B_x,
                                   int B_y,
                                   int thickness = 1 );

            void drawCircle      ( int x,
                                   int y,
                                   int radius,
                                   bool fill = false );

            void drawRing        ( int x,
                                   int y,
                                   int radius,
                                   int border,
                                   unsigned char color,
                                   unsigned char background_color );

            void drawTriangle    ( int A_x,
                                   int A_y,
                                   int B_x,
                                   int B_y,
                                   int C_x,
                                   int C_y,
                                   bool fill = false );

            void drawRectangle   ( int A_x,
                                   int A_y,
                                   int C_x,
                                   int C_y,
                                   bool fill = false );
};
//----------------------------------------------------------------------------------------------------------------------
#endif
