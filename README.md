# Opel Insignia A (facelift, 2015) climatronic panel [STM32G431KB]
The part number is [26202384](https://allegro.pl/listing?string=26202384). It's from Insignia A (facelift, 2015). A brute-force hack from my side based on [Insignia A (pre-facelift, 2009)](https://github.com/ufnalski/lin_bus_insignia_climatronic_panel_g431kb).

![Opel Insignia climatronic panel in action](/Assets/Images/opel_insignia_lift_climatronic_in_action.jpg)
![Opel Insignia climatronic panel PCB](/Assets/Images/opel_insignia_lift_climatronic_pcb.jpg)
![Opel Insignia climatronic panel frames](/Assets/Images/opel_insignia_lift_climatronic_lin_frames.JPG)

# Pinout

| Pin # | Signal                    |
|:-----:|:-------------------------:|
| 1     | 12 V                      |
| 3     | CAN bus (single wire)[^1] |
| 9     | LIN bus                   |
| 10    | GND                       |

![Opel Insignia climatronic panel pinout](/Assets/Images/opel_insignia_lift_climatronic_pinout.jpg)
![Opel Insignia climatronic panel connector](/Assets/Images/opel_insignia_lift_climatronic_connector.jpg)

[^1]: Not used in this hack. Don't worry, we will definitely play with single wire CAN transceivers during our workshops.

# Missing files?
Don't worry :slightly_smiling_face: Just log in to MyST and hit Alt-K to generate /Drivers/CMCIS/ and /Drivers/STM32G4xx_HAL_Driver/ based on the .ioc file. After a couple of seconds your project will be ready for building.

# What's inside?
* [TJA1021T LIN transceiver](https://www.nxp.com/part/TJA1021T) (NXP)
* [NCV7356 single wire CAN transceiver](https://www.onsemi.com/pdf/datasheet/ncv7356-d.pdf) (ON Semiconductor [onsemi])
* [Renesas uP D78F1832 (A2) 8-bit microcontroller](https://www.renesas.com/en) (Renesas, NEC)
* [PCA85162T automotive LCD driver](https://www.nxp.com/products/interfaces/lcd-drivers/32-x-4-automotive-lcd-driver-for-low-multiplex-rates:PCA85162T) (NXP)
* [SN0502045 voltage regulator(?)](https://e2e.ti.com/support/microcontrollers/msp-low-power-microcontrollers-group/msp430/f/msp-low-power-microcontroller-forum/1183803/datasheet-request-part-no-sn0502045) (TI)

# Scanners
* [LIN bus RX scanner](https://github.com/ufnalski/lin_bus_rx_scanner_g431kb)
* [LIN bus TX scanner](https://github.com/ufnalski/lin_bus_tx_scanner_g431kb)

# Call for action
Create your own [home laboratory/workshop/garage](http://ufnalski.edu.pl/control_engineering_for_hobbyists/2025_dzien_otwarty_we/Dzien_Otwarty_WE_2025_Control_Engineering_for_Hobbyists.pdf)! Get inspired by [ControllersTech](https://www.youtube.com/@ControllersTech), [DroneBot Workshop](https://www.youtube.com/@Dronebotworkshop), [Andreas Spiess](https://www.youtube.com/@AndreasSpiess), [GreatScott!](https://www.youtube.com/@greatscottlab), [bitluni's lab](https://www.youtube.com/@bitluni), [ElectroBOOM](https://www.youtube.com/@ElectroBOOM), [Phil's Lab](https://www.youtube.com/@PhilsLab), [atomic14](https://www.youtube.com/@atomic14), [That Project](https://www.youtube.com/@ThatProject), [Paul McWhorter](https://www.youtube.com/@paulmcwhorter), [Max Imagination](https://www.youtube.com/@MaxImagination), [Nikodem Bartnik](https://www.youtube.com/@nikodembartnik), [Stuff Made Here](https://www.youtube.com/@StuffMadeHere), [Mario's Ideas](https://www.youtube.com/@marios_ideas), [Aaed Musa](https://www.aaedmusa.com/), and many other professional hobbyists sharing their awesome projects and tutorials! Shout-out/kudos to all of them!

> [!WARNING]
> Human-machine interfaces - do try them at home :exclamation:

200+ challenges to start from: [Control Engineering for Hobbyists at the Warsaw University of Technology](http://ufnalski.edu.pl/control_engineering_for_hobbyists/Control_Engineering_for_Hobbyists_list_of_challenges.pdf).

Stay tuned :sunglasses:
