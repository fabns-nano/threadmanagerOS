#include "pico_motor_driver.h"

PicoMotorDriver::PicoMotorDriver(int gpio_DIR,
                                 int gpio_CLK,
                                 int gpio_EN,
                                 int gpio_FAULT)
    : StepperMotor(gpio_CLK, gpio_DIR, gpio_EN) {
  if (gpio_FAULT >= 0) {
    this->m_gpio_FAULT = std::shared_ptr<Gpio>(new Gpio(gpio_FAULT));
    this->m_gpio_FAULT->setDirection(Gpio::Direction::kInput);
  } else {
    this->m_gpio_FAULT = NULL;
  }
  if (gpio_EN >= 0) {
    this->enable();
  }
}

bool PicoMotorDriver::isFaulty(void) {
  if (this->m_gpio_FAULT != NULL) {
    return !((bool)this->m_gpio_FAULT->getValue());
  } else {
    return false;
  }
}

PicoMotorDriver::~PicoMotorDriver() {}
