# CH559sdccUSBHost

Modified version of the firmware for use with the Inside Gadgets USB adapter
https://shop.insidegadgets.com/product/gameboy-usb-keyboard-adapter/

Adds mouse support (at least for some logitech mice)

For use with this GBDK example:
https://github.com/bbbbbr/gameboy-usb-mouse

If the modified firmware gets too large and the flasher tool gives an error, see:
https://github.com/atc1441/chflasher/issues/5#issuecomment-3190243433


--------------------------------------------

Code for the CH559 chip from WCH to use as a USB host, you can connect a mouse or keyboard to it and it will output a simple protocol via serial port 1.

you can edit the files and compile it via the compile.bat on windows, sdcc is included, so no extra tools needed.

This repo is made together with this explanation video:(click on it)
[![YoutubeVideo](https://img.youtube.com/vi/Th88RiSmj2w/0.jpg)](https://www.youtube.com/watch?v=Th88RiSmj2w)

NEW: the chflasher.exe can be used to upload a bin firmware to ch55x chips, it will be uploaded directly after compile, no WCH tool needed anymore.
Please install the libusb-win32 driver with the zadig tool ( https://zadig.akeo.ie/ ) to enable access to usb for the tool.

Including Arduino Example code to either output the data to serial or onto an st7789 display.

