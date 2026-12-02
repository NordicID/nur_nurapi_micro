# NurMicroApi
This is lightweight API implementeation for NUR module. 
It is meant to use with devices with limited resources, such as micro controllers.

# Repository layout
* `src/` - API sources (single copy, shared by all targets)
* `examples/` - Arduino example sketches
* `library.properties`, `keywords.txt` - Arduino library metadata; the repository root is the Arduino library
* `WinMicroTest/` - Win32 test console application

# Examples
* Arduino
  * Simple inventory example in `examples/NurExample`. Tested with Arduino Pro Mini.
  
* WinMicroTest
  * Win32 visual studio sample console project provided under WinMicroTest folder. Can also be built with CMake (`WinMicroTest/CMakeLists.txt`).

# Arduino library
## Installation
* Arduino IDE: Sketch -> Include Library -> Manage Libraries..., search for "NurMicroApi", or
* Download this repository as ZIP (Code -> Download ZIP) and add it with Sketch -> Include Library -> Add .ZIP Library...

## Usage
1. Include `NurMicroApi.h` in your sketch.
2. Open example from menu: File -> Examples -> NurMicroApi -> NurExample
3. Change baudrates and software serial pins to match your Arduino HW.

In the example the NUR module is connected to Arduino via software serial pin 10 (RX) and pin 11 (TX) with baudrate 38400.
HW serial is used as print output.
  
# NUR Low level protocol docs
see [nur_sdk/Embedded MCU](https://github.com/NordicID/nur_sdk/tree/master/embedded)

### License
All source files in this repository is provided under terms specified in [LICENSE](LICENSE) file.
