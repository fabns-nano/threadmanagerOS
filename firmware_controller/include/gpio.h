
#include <gpiod.h>
#include <poll.h>
#include <fstream>
#include <string>

/** @addtogroup drive */
/** @{ */
#ifndef GPIO_H
#define GPIO_H

namespace ELA {

int write(std::string path, std::string filename, std::string value);
int write(std::string path, std::string filename, int value);
std::string read(std::string path, std::string filename);

}  // namespace ELA

typedef int (*CallbackType)(int);
/**
 * The constructor will set up the states and export the pin.
 * @param chip_name The GPIO bank to be set
 * @param line_offset The GPIO line to be set
 * @param custom_name The GPIO name to be set (Optional)
 */
class Gpio {
 public:
  enum class Direction {
    kInput = 0,      /**< Input GPIO Direction */
    kOutput = 1,     /**< Output GPIO Direction */
    kOutputLow = 2,  /**< Output GPIO Direction Initializing with Low Value */
    kOutputHigh = 3, /**< Output GPIO Direction Initializing with High Value */
  };
  enum class Value {
    kLow = 0,
    kHigh = 1,
  };
  enum class Edge {
    kNone = 0,
    kRising = 1,
    kFalling = 2,
    kBoth = 3,
  };

 private:
  std::string m_chip_name{"gpiochipX"};
  unsigned int m_line_offset{0};
  std::string m_custom_name{"unused-default"};
  bool m_is_active_low{false};
  bool m_is_valid{false};

  struct gpiod_chip* m_chip;  //    the chip object
  struct gpiod_line* m_line;  //    the line object (fundamental after the request)

 public:
  Gpio(const std::string& chip_name,
       unsigned int line_offset,
       const std::string& custom_name = "used-unnamed",
       Gpio::Direction dir = Gpio::Direction::kInput);

  Gpio(unsigned int gpio_addr, const std::string& custom_name = "used-unnamed");

  virtual std::string getName() {
    return m_chip_name;
  } /**< Returns the GPIO chip name as an std::string. */

  bool isValid() const { return m_is_valid; }

  virtual int getLine() {
    return m_line_offset;
  } /**< Returns the GPIO line as an int. */

  virtual std::string getCustomName() {
    return m_custom_name;
  } /**< Returns the GPIO custom name as an std::string. */

  virtual bool getActiveLow() {
    return m_is_active_low;
  } /**< Returns the GPIO active_low as an bool. */

  //    general Input and Output Settings
  virtual int setDirection(Gpio::Direction);
  virtual Gpio::Direction getDirection();
  virtual int setValue(Gpio::Value);
  virtual int toggleOutput();
  virtual Gpio::Value getValue();
  virtual int setActiveLow(bool isLow = true);  // low=1, high=0
  virtual int setActiveHigh();                  // default

  //    advanced INPUT: Detect input edges; threaded and non-threaded
  virtual int setEdgeType(Gpio::Edge);
  virtual int configIrqHandler(Gpio::Edge edge = Gpio::Edge::kBoth);

  /**
   * Method to set the communication timeout flag
   *
   * @param void
   *
   * @return void
   *
   */
  virtual int getIrqTriggered();
  virtual ~Gpio();

  /**
   * Clears the interrupt data if any event has ocurred
   *
   * @param void
   *
   * @return void
   * @note This method should be called before any other method that throw an
   * event
   */
  virtual void clearIrq();

 private:
  static const int kMaxGpioPin = 511;  //    gpio pin max number
  static const int kMinGpioPin = 288;  //    gpio chips max number

  CallbackType m_callbackFunction;
  /**
   * @brief  Pollfd structure to monitor gpio events.
   *
   */
  struct pollfd m_poll_gpio;

  /**
   * @brief Member to hold the gpio file descriptor to monitor events
   *
   */
  int m_irq_fd;
};

#endif /*    gPIO_H_ */
       /** @} */