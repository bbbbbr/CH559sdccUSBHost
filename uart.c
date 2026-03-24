
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "CH559.h"
#include "util.h"
#include "uart.h"

uint8_t __xdata uartRxBuff[64];
uint8_t __xdata rxPos = 0;
uint8_t lastChar = 0;

void processUart(){
    while(RI){
            RI=0;
            uartRxBuff[rxPos] = SBUF;
            if (uartRxBuff[rxPos]=='\n' || rxPos >= 64){
                for (uint8_t i = 0; i < rxPos; i ++ )
                    {
                        printf( "0x%02X ",uartRxBuff[i]);
                    }
                    printf("\n");
                if(uartRxBuff[0]=='k'){
                //if(uartRxBuff[1]==0x61)LED=0;
                //if(uartRxBuff[1]==0x73)LED=1;
                if(uartRxBuff[1]=='b')runBootloader();
                }
            rxPos=0;
            }else{
            rxPos++;
            }
        }
}

void sendProtocolMSG(unsigned char msgtype, unsigned short length, unsigned char type, unsigned char device, unsigned char endpoint, unsigned char __xdata *msgbuffer){
   /* unsigned short i;
    putchar(0xFE);	
	putchar(length);
	putchar((unsigned char)(length>>8));
	putchar(msgtype);
	putchar(type);
	putchar(device);
	putchar(endpoint);
	putchar(0);
	putchar(0);
	putchar(0);
	putchar(0);
	for (i = 0; i < length; i++)
	{
		putchar(msgbuffer[i]);
	}
	putchar('\n');*/
}

void sendHidPollMSG(unsigned char msgtype, unsigned short length, unsigned char type, unsigned char device, unsigned char endpoint, unsigned char __xdata *msgbuffer,unsigned char idVendorL,unsigned char idVendorH,unsigned char idProductL,unsigned char idProductH){
   /* unsigned short i;
    putchar(0xFE);	
	putchar(length);
	putchar((unsigned char)(length>>8));
	putchar(msgtype);
	putchar(type);
	putchar(device);
	putchar(endpoint);
	putchar(idVendorL);
	putchar(idVendorH);
	putchar(idProductL);
	putchar(idProductH);
	for (i = 0; i < length; i++)
	{
		putchar(msgbuffer[i]);
	}
	putchar('\n');*/
	
	
	
    unsigned char devType = type;
	
	
    if (devType == Usage_KEYBOARD) {
    	// Inside Gadgets keyboard printing + device type as a prefix
    	unsigned char charTyped = msgbuffer[2] + 93;
    	if (charTyped != 0x5D) {
    		if (lastChar != charTyped) {

                // Optionally prefix device type
                // putchar(devType);

    			// Detect shift
    			if (msgbuffer[0] == 2) {
    				//putchar(15);
    				putchar(charTyped - 32);
    			}
    			else {
    				putchar(charTyped);
    			}
    			lastChar = charTyped;
    		}
    	}
    	else {
    		//putchar(0);
    		lastChar = 0;
    	}
    }
	
    else if (devType == Usage_MOUSE) {
        // Ref: https://github.com/atc1441/CH559sdccUSBHost/blob/2c9ae6b5aeed6b4de3640f22510523d9c5629a16/USBhostDisplayDemo/USBhostDisplayDemo.ino

        // TODO: look into setting the mouse into BOOT mode for a more consistent data structure
        // #define HID_SET_PROTOCOL        0x0B
        // https://wiki.osdev.org/USB_Human_Interface_Devices#%22SetProtocol%22_request

        #define MOUSE_BUTTON_LEFT          0x01u
        #define MOUSE_BUTTON_RIGHT         0x02u
        #define MOUSE_BUTTON_MIDDLE        0x04u  // Usually. Other fancy side buttons may be 0x08, 0x10, etc
        #define MOUSE_BUTTON_MASK          (MOUSE_BUTTON_LEFT | MOUSE_BUTTON_RIGHT | MOUSE_BUTTON_MIDDLE)
        #define X_DIR_POS                  0x10u
        #define Y_DIR_POS                  0x20u

        // The current adapter implementation of the AVR in between GB and CH559 means
        // it's not possible to tell the difference between no data (0x00) and zero.
        // So force all bytes to be non-zero using various bits as indicators
        // to help detect dropped bytes or no data ready bytes
        #define FORCE_NONZERO_BIT_BUTTONS  0x40u
        #define FORCE_NONZERO_BIT_MOVE     0x80u

        #define X_MOVE_MAX                 127 // Max value without MSBit set
        #define Y_MOVE_MAX                 127 // Max value without MSBit set
        #define X_MOVE_SCALEDOWN           1 // 2
        #define Y_MOVE_SCALEDOWN           1 // 2        

        #define UPDATE_THRESHOLD   4u  // 8u  // 16u works, but is a little slow
        #define UDPATE_RESET       0u

        // Accumulate x,y movement between hid reports so they can be merged
        // over time to reduce the transmit rate to something that doesn't
        // overwhelm the uart and Game Boy
        static int16_t x_delta = 0;
        static int16_t y_delta = 0;
        static uint8_t buttons_prev = 0u;
        static uint8_t update_counter = UDPATE_RESET;


        #define SIGN_BIT_S12    0x0800u
        #define SIGN_EXTEND_S12 0xF000u
        // On Logitech mouse: X and Y are 12 bit signed numbers
        // [3]7..0 -> 7..0, [4]3..0 -> 11..8
        // [4]7..4 -> 3..0, [4]7..0 -> 11..4
        uint16_t x_delta_12bit_raw = (uint16_t)msgbuffer[3] | (((uint16_t)msgbuffer[4] & 0x0Fu) << 8);
        uint16_t y_delta_12bit_raw = ((uint16_t)(msgbuffer[4] >> 4)) | ((uint16_t)msgbuffer[5] << 4);

        if (x_delta_12bit_raw & SIGN_BIT_S12) x_delta_12bit_raw |= SIGN_EXTEND_S12;
        if (y_delta_12bit_raw & SIGN_BIT_S12) y_delta_12bit_raw |= SIGN_EXTEND_S12;

        // Accumulate the X,Y directional movement
        x_delta += (int16_t)x_delta_12bit_raw;
        y_delta += (int16_t)y_delta_12bit_raw;

        // Mask to only typical main mouse buttons
        uint8_t buttons = (msgbuffer[1] & MOUSE_BUTTON_MASK);

        // Send out a transfer on button presses or sufficient time elapsed
        update_counter++;
        if ((buttons != buttons_prev) || (update_counter >= UPDATE_THRESHOLD)) {

            // The button byte is the only byte with MSBit set to help keep alignment
            uint8_t buttons_and_signs = buttons;

            // Store sign as bits along with the buttons and strip sign (negate) if needed
            if (x_delta > 0) buttons_and_signs |= X_DIR_POS;
            else x_delta *= -1;

            if (y_delta > 0) buttons_and_signs |= Y_DIR_POS;
            else y_delta *= -1;

            // Slow down mouse movement for the Low Res Game Boy Screen
            uint16_t x_delta_u16 = ((uint16_t)x_delta) >> X_MOVE_SCALEDOWN;
            uint16_t y_delta_u16 = ((uint16_t)y_delta) >> Y_MOVE_SCALEDOWN;

            // Or, no down sampling
            // uint16_t x_delta_u16 = (uint16_t)x_delta;
            // uint16_t y_delta_u16 = (uint16_t)y_delta;

            // Clamp max movement per sample to 0 - 127 to fit in a single byte
            // and have a spare indicator bit
            if (x_delta_u16 > X_MOVE_MAX) x_delta_u16 = X_MOVE_MAX;
            if (y_delta_u16 > Y_MOVE_MAX) y_delta_u16 = Y_MOVE_MAX;

            // Only transfer if there is movement or button presses
            // if (buttons != 0) {
            if ((x_delta_u16 != 0) || (y_delta_u16 != 0) || (buttons != buttons_prev)) {
                // Sending more than 3 bytes results in some kind of overflow/stomping of previous data, perhaps on the AVR side

                // Send buttons with 
                putchar( buttons_and_signs        | FORCE_NONZERO_BIT_BUTTONS);
                putchar( ((uint8_t) x_delta_u16) | FORCE_NONZERO_BIT_MOVE);
                putchar( ((uint8_t) y_delta_u16) | FORCE_NONZERO_BIT_MOVE);
            }

            x_delta = 0;
            y_delta = 0;
            update_counter = UDPATE_RESET;
        }

        buttons_prev = buttons;    
    }
}