/**
 * @file setup.h
 * @brief Hardware Definitions used on Release System.
 *
 * - \subpage Subsystem: System
 *
 * \date Jul 2020
 */
/** @addtogroup system */
/** @{ */
#ifndef SETUP_H
#define SETUP_H

static constexpr int kImx8Default{480};
static constexpr int kImx8Shift{32};

static constexpr int kImx8GpioControllerGPIO0{0};
static constexpr int kImx8GpioControllerGPIO1{1};
static constexpr int kImx8GpioControllerGPIO2{2};
static constexpr int kImx8GpioControllerGPIO3{3};
static constexpr int kImx8GpioControllerGPIO4{4};
static constexpr int kImx8GpioControllerGPIO5{5};
static constexpr int kImx8GpioControllerGPIO6{6};

static constexpr std::string_view kImx8GpioBank0{"gpiochip0"};
static constexpr std::string_view kImx8GpioBank1{"gpiochip1"};
static constexpr std::string_view kImx8GpioBank2{"gpiochip2"};
static constexpr std::string_view kImx8GpioBank3{"gpiochip3"};
static constexpr std::string_view kImx8GpioBank4{"gpiochip4"};
static constexpr std::string_view kImx8GpioBank5{"gpiochip5"};
static constexpr std::string_view kImx8GpioBank6{"gpiochip6"};

#define gpioMacro(controller, number) \
  (kImx8Default - kImx8Shift * controller + number)

/**********************
 * GPIO Pìns
 **********************/
// Dummy GPIO to Yet Unaccessible Pins
static constexpr int kGPIO11{224};

/* GPIO connected to PFW board */
/* No descriptor */
static constexpr int kGPIOPZ01{201};
/* No descriptor */
static constexpr int kGPIOPZ00{200};
/* No descriptor */
static constexpr int kGPIOPV03{171};
/* No descriptor */
static constexpr int kGPIOPV04{172};
/* No descriptor */
static constexpr int kGPIOPV05{173};
/* No descriptor */
static constexpr int kGPIOPY07{199};
/* No descriptor */
static constexpr int kGPIOPY06{198};
/* No descriptor */
static constexpr int kGPIOPY05{197};
/* No descriptor */
static constexpr int kGPIOPY04{196};
/* No descriptor */
static constexpr int kGPIOPCC05{229};
/* No descriptor */
static constexpr int kGPIOPW05{181};
/* No descriptor */
static constexpr int kGPIOPEE05{245};
/* No descriptor */
static constexpr int kGPIOPFF01{249};

/************************
 * CCD
 ************************/
/* External Trigger X1 - 134 | LSIO.GPIO0.IO21  */
static constexpr int kCCDOutputGpioNumber{21};
static constexpr int kCCDOutputGPIO =
    gpioMacro(kImx8GpioControllerGPIO0, kCCDOutputGpioNumber);

/************************
 * Filter Wheel
 ************************/
/* X1 - 160 | LSIO.GPIO5.15*/
static constexpr int kFilterWhlHomeGpioNumber{15};
static constexpr int kFilterWhlHomeGPIO =
    gpioMacro(kImx8GpioControllerGPIO5, kFilterWhlHomeGpioNumber);

/* X1 - 158 | LSIO.GPIO5.22*/
static constexpr int kFilterWhlPosGpioNumber{22};
static constexpr int kFilterWhlPosGPIO =
    gpioMacro(kImx8GpioControllerGPIO5, kFilterWhlPosGpioNumber);

/* X1 - 144 | LSIO.GPIO5.17*/
static constexpr int kFilterWhlClkGpioNumber{17};
static constexpr int kFilterWhlClkGPIO =
    gpioMacro(kImx8GpioControllerGPIO5, kFilterWhlClkGpioNumber);

/* X1 - 162 | LSIO.GPIO5.16 */
static constexpr int kFilterWhlDirGpioNumber{16};
static constexpr int kFilterWhlDirGPIO =
    gpioMacro(kImx8GpioControllerGPIO5, kFilterWhlDirGpioNumber);

/* X1 -  152 | LSIO.GPIO5.20*/
static constexpr int kFilterWhlEnGpioNumber{20};
static constexpr int kFilterWhlEnGPIO =
    gpioMacro(kImx8GpioControllerGPIO5, kFilterWhlEnGpioNumber);

/************************
 * CCD
 ************************/
/* Fire O8 X1 - 136 | LSIO.GPIO0.IO20 */
static constexpr int kCCDInputGpioNumber{20};
static constexpr int kCCDInputGPIO =
    gpioMacro(kImx8GpioControllerGPIO0, kCCDInputGpioNumber);

/************************
 * PCS - comunication
 ************************/
/*  Flipper Feedback - Rx | X1 - 140 | LSIO.GPIO1.IO09 */
static constexpr int kPCSRxGpioNumber{9};
static constexpr int kPCSRx =
    gpioMacro(kImx8GpioControllerGPIO1, kPCSRxGpioNumber);

/************************
 * Led Status
 ************************/
/* FLIPPER_CNTRL (sch) <=> kLedStatus (firmware) | X1 - 138 | LSIO.GPIO1.IO08
 */
static constexpr int kLedStatusGpioNumber{8};
static constexpr int kLedStatus =
    gpioMacro(kImx8GpioControllerGPIO1, kLedStatusGpioNumber);

/************************
 * Picomotor
 ************************/
// /* X1 - 03 | LSIO.GPIO0.IO09 */
// static constexpr int kPicoMotorDirGpioNumber{9};
// static constexpr int kPicomotorDir =
//     gpioMacro(kImx8GpioControllerGPIO0, kPicoMotorDirGpioNumber);

// /* X1 - 05 | LSIO.GPIO0.IO12 */
// static constexpr int kPicomotorClkGpioNumber{12};
// static constexpr int kPicomotorClk =
//     gpioMacro(kImx8GpioControllerGPIO0, kPicomotorClkGpioNumber);

// /* X1 - 11 | LSIO.GPIO4.IO01 */
// static constexpr int kPicomotorEnGpioNumber{1};
// static constexpr int kPicomotorEn =
//     gpioMacro(kImx8GpioControllerGPIO4, kPicomotorEnGpioNumber);

// /* X1 - 13 | LSIO.GPIO4.IO02   */
// static constexpr int kPicomotorFaultGpioNumber{2};
// static constexpr int kPicomotorFault =
//     gpioMacro(kImx8GpioControllerGPIO4, kPicomotorFaultGpioNumber);

// clk
static constexpr int kPicomotorClkGpioNumber{8};
static constexpr int kPicomotorClk =
    gpioMacro(kImx8GpioControllerGPIO0, kPicomotorClkGpioNumber);
// dir
static constexpr int kPicoMotorDirGpioNumber{9};
static constexpr int kPicomotorDir =
    gpioMacro(kImx8GpioControllerGPIO0, kPicoMotorDirGpioNumber);
// en
static constexpr int kPicomotorEnGpioNumber{12};
static constexpr int kPicomotorEn =
    gpioMacro(kImx8GpioControllerGPIO0, kPicomotorEnGpioNumber);
// ctrl
static constexpr int kPicomotorCtrlGpioNumber{13};
static constexpr int kPicomotorCtrl =
    gpioMacro(kImx8GpioControllerGPIO0, kPicomotorCtrlGpioNumber);
// rst
static constexpr int kPicomotorRstGpioNumber{01};
static constexpr int kPicomotorRst =
    gpioMacro(kImx8GpioControllerGPIO4, kPicomotorRstGpioNumber);
// mode
static constexpr int kPicomotorModeGpioNumber{02};
static constexpr int kPicomotorMode =
    gpioMacro(kImx8GpioControllerGPIO4, kPicomotorModeGpioNumber);
/************************
 * Side light
 ************************/
/* Laser interlock (Schematic) <=> side light (firmware) | X1 - 6 |
 * LSIO.GPIO0.IO22 */
static constexpr int kSideLightGpioNumber{21};
static constexpr int kSideLightControl =
    gpioMacro(kImx8GpioControllerGPIO6, kSideLightGpioNumber);

/************************
 * Sample light
 ************************/
static constexpr std::string_view kSampleLightChip{"3"};
static constexpr std::string_view kSamplePWMPin{"0"};

/************************
 * PFA IO
 ************************/
/* LSIO.GPIO2.IO26 */
static constexpr int kPfaBusEnableGpioNumber{26};
static constexpr int kPfaBusEnable =
    gpioMacro(kImx8GpioControllerGPIO2, kPfaBusEnableGpioNumber);

/* LSIO.GPIO6.IO17 */
static constexpr int kPfaOutBusEnableGpioNumber{17};
static constexpr int kPfaOutBusEnable =
    gpioMacro(kImx8GpioControllerGPIO6, kPfaOutBusEnableGpioNumber);

/*LSIO.GPIO3.IO20*/
static constexpr int kPfaStatus15NGpioNumber{20};
static constexpr int kPfaStatus15N =
    gpioMacro(kImx8GpioControllerGPIO3, kPfaStatus15NGpioNumber);

/*LSIO.GPIO3.IO22*/
static constexpr int kPfaStatus15PGpioNumber{22};
static constexpr int kPfaStatus15P =
    gpioMacro(kImx8GpioControllerGPIO3, kPfaStatus15PGpioNumber);

/*LSIO.GPIO4.IO26*/
static constexpr int kPfaStatus150NGpioNumber{26};
static constexpr int kPfaStatus150N =
    gpioMacro(kImx8GpioControllerGPIO4, kPfaStatus150NGpioNumber);

/*LSIO.GPIO1.IO13 */
static constexpr int kPfaStatus150PGpioNumber{13};
static constexpr int kPfaStatus150P =
    gpioMacro(kImx8GpioControllerGPIO1, kPfaStatus150PGpioNumber);

/*LSIO.GPIO4.IO21*/
static constexpr int kPfaFaultIONGpioNumber{21};
static constexpr int kPfaFaultION =
    gpioMacro(kImx8GpioControllerGPIO4, kPfaFaultIONGpioNumber);

/*LSIO.GPIO4.IO20*/
static constexpr int kPfaFaultIOPGpioNumber{20};
static constexpr int kPfaFaultIOP =
    gpioMacro(kImx8GpioControllerGPIO4, kPfaFaultIOPGpioNumber);

/************************
 * FPGA
 ************************/
/* X1 - 201 | LSIO.GPIO0.IO04  */
static constexpr int kFPGAStreamOvflwGpioNumber{4};
static constexpr std::string_view kFpgaStreamOvflwGpioBank{kImx8GpioBank0};

/* X1 - 203 | LSIO.GPIO0.IO03 */
static constexpr int kFpgaFreqScanBusyGpioNumber{3};
static constexpr std::string_view kFpgaFreqScanBusyGpioBank{kImx8GpioBank0};

/* X1 - 187 | LSIO.GPIO2.IO31 */
static constexpr int kFpgaProbeFoundGpioNumber{31};
static constexpr std::string_view kFpgaProbeFoundGpioBank{kImx8GpioBank2};

/* X1 - 273 | LSIO.GPIO2.IO23 */
static constexpr int kFpgaResetGpioNumber{23};
static constexpr int kFpgaReset =
    gpioMacro(kImx8GpioControllerGPIO2, kFpgaResetGpioNumber);

/* X1 - 215 | LSIO.GPIO2.IO15  */
static constexpr int kFpgaOscOvflwGpioNumber{15};
static constexpr std::string_view kFpgaOscOvflwGpioBank{kImx8GpioBank2};

/* X1 - 217 | LSIO.GPIO2.IO14 */
static constexpr int kFpgaRwGpioNumber{14};
static constexpr int kFpgaRwGPIO =
    gpioMacro(kImx8GpioControllerGPIO2, kFpgaRwGpioNumber);

/* X1 - 148 | LSIO.GPIO5.IO19 */
static constexpr int kFpgaStreamDisGpioNumber{19};
static constexpr std::string_view kFpgaStreamDisGpioBank{kImx8GpioBank5};

/* X1 - 150 | LSIO.GPIO5.IO14 */
static constexpr int kFpgaStramEnbGpioNumber{14};
static constexpr std::string_view kFpgaStreamEnbGpioBank{kImx8GpioBank5};

/* X1 - 249 | LSIO.GPIO6.IO18  */
static constexpr int kFpgaProbeDoneGpioNumber{18};
static constexpr std::string_view kFpgaProbeDoneGpioBank{kImx8GpioBank6};

/* LSIO.GPIO4.IO25 */
static constexpr int kPLLLockGpioNumber{25};
static constexpr int kPLLLock =
    gpioMacro(kImx8GpioControllerGPIO4, kPLLLockGpioNumber);

// Reset FS is now a Register

/************************
 * SPI Config
 ************************/
static constexpr unsigned int kFpgaSpiBus = 2;
static constexpr unsigned int kFpgalSpiDevice = 0;
static constexpr uint32_t kFpgaSpiClock = 5'000'000;

/************************
 * PIA and PCS serial port to find
 ************************/
static constexpr int kMinSerialNumberToFind = {0};
static constexpr int kMaxSerialNumberToFind = {10};

/************************
 * PCS registers Config
 ************************/
enum class PcsRegisters : unsigned int {
  kStrayCapacitaceAdjustment = 0, /*< Used to make adjustments to compensate for
                                     the effect of stray capacitance  */
  kExcitationSignalAdjustment = 1, /*< Used to adjust the excitation signal */
  kExcitationSignalReduce =
      2,              /*< Used to multiply the excitation signal by 1 or 0.1*/
  kOperationMode = 3, /*< operating mode, STM or AFM : on=STM, off=AFM */
  kExcitationBySample =
      4, /*<excitation by tip or sample : on=sample, off=tip */
  kExcitationFinalGain = 5, /*<Read only, used to view current excitation gain
                multiplied by 1000*/
  kStrayCapacitanceAdjustmentPercent =
      6, /* Used to adjust new capacitance compensation in percent * 10 */
  kExcitationValueFactorLow =
      7, /* Used to send divider factor to reduce signal - low part*/
  kExcitationValueFactorHigh =
      8, /* Used to send divider factor to reduce signal - high part*/
  kSTMSignalGain = 9 /* Adjust send stage gain for STM signal */
};

#endif /* SETUP_H_ */
       /** @} */