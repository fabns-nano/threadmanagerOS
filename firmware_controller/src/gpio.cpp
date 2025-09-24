#include "gpio.h"

#include <cmath>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

/**
 * Dummy GPIO implementation for development/testing on non-target hardware
 * All operations are simulated with console output
 */

// Dummy implementations for ELA namespace functions
namespace ELA {
int write(std::string path, std::string filename, std::string value) {
  std::cout << "[ELA] Writing to " << path << "/" << filename << ": " << value
            << std::endl;
  return 0;
}

int write(std::string path, std::string filename, int value) {
  std::cout << "[ELA] Writing to " << path << "/" << filename << ": " << value
            << std::endl;
  return 0;
}

std::string read(std::string path, std::string filename) {
  std::cout << "[ELA] Reading from " << path << "/" << filename
            << ": dummy_value" << std::endl;
  return "dummy_value";
}
}  // namespace ELA

/**
 * The constructor will simulate setting up the states and exporting the pin.
 * @param chip_name The GPIO bank to be set
 * @param line_offset The GPIO line to be set
 * @param custom_name The GPIO name to be set (Optional)
 */
Gpio::Gpio(const std::string& chip_name,
           unsigned int line_offset,
           const std::string& custom_name,
           Gpio::Direction dir)
    : m_chip_name(chip_name),
      m_line_offset(line_offset),
      m_custom_name(custom_name),
      m_is_active_low(false),
      m_is_valid(false),
      m_chip(nullptr),
      m_line(nullptr),
      m_callbackFunction(nullptr),
      m_irq_fd(-1) {
  std::cout << "[GPIO] Opening chip '" << m_chip_name << "' line "
            << m_line_offset;
  if (!m_custom_name.empty()) {
    std::cout << " ('" << m_custom_name << "')";
  }
  std::cout << std::endl;

  // Simulate setting direction
  std::cout << "[GPIO] Setting direction to ";
  switch (dir) {
    case Direction::kInput:
      std::cout << "INPUT";
      break;
    case Direction::kOutput:
      std::cout << "OUTPUT (initial: LOW)";
      break;
    case Direction::kOutputLow:
      std::cout << "OUTPUT LOW";
      break;
    case Direction::kOutputHigh:
      std::cout << "OUTPUT HIGH";
      break;
  }
  std::cout << std::endl;

  m_is_valid = true;
}

Gpio::Gpio(unsigned int gpio_addr, const std::string& custom_name)
    : m_custom_name(custom_name),
      m_is_active_low(false),
      m_is_valid(false),
      m_chip(nullptr),
      m_line(nullptr),
      m_callbackFunction(nullptr),
      m_irq_fd(-1) {
  // Simulate the address calculation
  int chip_bank = 0;
  bool build_error = false;

  if (((gpio_addr > kMaxGpioPin) || (gpio_addr < kMinGpioPin))) {
    std::cout << "[GPIO] ERROR: GPIO address out of range: " << gpio_addr
              << std::endl;
    // build_error = true;
  }

  if (!build_error) {
    if (gpio_addr < 480) {
      chip_bank = static_cast<int>(std::floor((480 - gpio_addr) / 32) + 1);
    }

    m_chip_name = "gpiochip" + std::to_string(chip_bank);
    m_line_offset = (gpio_addr - 480 + 32 * chip_bank);

    std::cout << "[GPIO] Calculated chip: " << m_chip_name
              << ", line: " << m_line_offset << " from address: " << gpio_addr;
    if (!m_custom_name.empty()) {
      std::cout << " ('" << m_custom_name << "')";
    }
    std::cout << std::endl;

    m_is_valid = true;
  } else {
    m_is_valid = false;
  }
}

int Gpio::setDirection(Gpio::Direction dir) {
  std::cout << "[GPIO] " << m_chip_name << ":" << m_line_offset
            << " - Setting direction to ";

  switch (dir) {
    case Direction::kInput:
      std::cout << "INPUT";
      break;

    case Direction::kOutput:
    case Direction::kOutputLow:
      std::cout << "OUTPUT (LOW)";
      break;

    case Direction::kOutputHigh:
      std::cout << "OUTPUT (HIGH)";
      break;

    default:
      std::cout << "UNKNOWN";
      return -1;
  }
  std::cout << std::endl;
  return 0;
}

int Gpio::setValue(Gpio::Value val) {
  std::cout << "[GPIO] " << m_chip_name << ":" << m_line_offset
            << " - Setting value to ";

  switch (val) {
    case Gpio::Value::kLow:
      std::cout << "LOW";
      break;

    case Gpio::Value::kHigh:
      std::cout << "HIGH";
      break;

    default:
      std::cout << "UNKNOWN";
      return -1;
  }
  std::cout << std::endl;
  return 0;
}

int Gpio::setEdgeType(Gpio::Edge val) {
  std::cout << "[GPIO] " << m_chip_name << ":" << m_line_offset
            << " - Setting edge type to ";

  switch (val) {
    case Edge::kNone:
      std::cout << "NONE";
      break;

    case Edge::kRising:
      std::cout << "RISING";
      break;

    case Edge::kFalling:
      std::cout << "FALLING";
      break;

    case Edge::kBoth:
      std::cout << "BOTH";
      break;

    default:
      std::cout << "UNKNOWN";
      return -1;
  }
  std::cout << std::endl;
  return 0;
}

int Gpio::setActiveLow(bool isLow) {
  std::cout << "[GPIO] " << m_chip_name << ":" << m_line_offset
            << " - Setting active ";
  std::cout << (isLow ? "LOW" : "HIGH") << std::endl;

  m_is_active_low = isLow;
  return 0;
}

int Gpio::setActiveHigh() {
  return setActiveLow(false);
}

Gpio::Value Gpio::getValue() {
  // Simulate reading a value (alternates between HIGH and LOW for demo)
  static bool simulated_state = false;
  simulated_state = !simulated_state;

  std::cout << "[GPIO] " << m_chip_name << ":" << m_line_offset
            << " - Reading value: ";
  std::cout << (simulated_state ? "HIGH" : "LOW") << std::endl;

  return simulated_state ? Value::kHigh : Value::kLow;
}

Gpio::Direction Gpio::getDirection() {
  // Simulate reading direction (defaults to INPUT for demo)
  std::cout << "[GPIO] " << m_chip_name << ":" << m_line_offset
            << " - Reading direction: INPUT" << std::endl;
  return Direction::kInput;
}

int Gpio::toggleOutput() {
  std::cout << "[GPIO] " << m_chip_name << ":" << m_line_offset
            << " - Toggling output" << std::endl;
  return 0;
}

int Gpio::configIrqHandler(Gpio::Edge edge) {
  std::cout << "[GPIO] " << m_chip_name << ":" << m_line_offset
            << " - Configuring IRQ handler for ";

  switch (edge) {
    case Edge::kRising:
      std::cout << "RISING edge";
      break;
    case Edge::kFalling:
      std::cout << "FALLING edge";
      break;
    case Edge::kBoth:
      std::cout << "BOTH edges";
      break;
    case Edge::kNone:
      std::cout << "NO edge";
      break;
  }
  std::cout << std::endl;

  // Simulate successful configuration
  m_irq_fd = 42;  // dummy fd
  m_poll_gpio.fd = m_irq_fd;
  m_poll_gpio.events = POLLIN;
  return 0;
}

int Gpio::getIrqTriggered() {
  // Simulate no interrupt triggered most of the time
  // You could modify this to simulate interrupts for testing
  std::cout << "[GPIO] " << m_chip_name << ":" << m_line_offset
            << " - Checking for IRQ trigger: ";
  std::cout << "No interrupt pending" << std::endl;

  return -1;  // No interrupt
}

void Gpio::clearIrq() {
  std::cout << "[GPIO] " << m_chip_name << ":" << m_line_offset
            << " - Clearing IRQ" << std::endl;
}

Gpio::~Gpio() {
  if (m_is_valid) {
    std::cout << "[GPIO] " << m_chip_name << ":" << m_line_offset
              << " - Closing GPIO" << std::endl;
  }
}