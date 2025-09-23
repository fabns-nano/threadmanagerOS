#include "stepper_motor.h"
#include "gpio.h"

#include <unistd.h>
#include <cmath>
#include <iostream>
#include <thread>

constexpr int kTimeKeepHigh = 360;  // microseconds

StepperMotor::StepperMotor(int m_gpio_CLK_pin,
                           int m_gpio_DIR_pin,
                           int m_gpio_EN_pin,
                           int m_gpio_CTRL_pin,
                           int m_gpio_RST_pin,
                           int m_gpio_MODE_pin)
    : m_gpio_CLK(m_gpio_CLK_pin, "Stepper-CLK"),
      m_gpio_DIR(m_gpio_DIR_pin, "Stepper-DIR"),
      m_gpio_EN(m_gpio_EN_pin, "Stepper-EN"),
      m_gpio_CTRL(m_gpio_CTRL_pin, "Stepper-CTRL"),
      m_gpio_RST(m_gpio_RST_pin, "Stepper-RST"),
      m_gpio_MODE(m_gpio_MODE_pin, "Stepper-MODE") {
  this->m_gpio_CLK.setDirection(Gpio::Direction::kOutput);
  this->m_gpio_DIR.setDirection(Gpio::Direction::kOutput);
  this->m_gpio_CLK.setValue(Gpio::Value::kLow);

  if (m_gpio_EN.isValid()) {
    m_gpio_EN.setDirection(Gpio::Direction::kOutput);
  }

  if (m_gpio_CTRL.isValid()) {
    m_gpio_CTRL.setDirection(Gpio::Direction::kOutput);
    m_gpio_CTRL.setValue(Gpio::Value::kLow);
  }

  if (m_gpio_RST.isValid()) {
    m_gpio_RST.setDirection(Gpio::Direction::kOutput);
    m_gpio_RST.setValue(Gpio::Value::kHigh);
  }

  if (m_gpio_MODE.isValid()) {
    m_gpio_MODE.setDirection(Gpio::Direction::kOutput);
  }

  //    disable the controller (not holding torque)
  this->disable();

  // the default speed in rpm
  this->m_uSecDelay = 0;
  this->m_stepsPerRevolution = 200;
  this->m_speed = 60;
  this->setSpeed(60);
  this->m_frequency = 1000;  // same ters1

  //    adding to prevent warnings
  this->m_asleep = false;
  this->m_enabled = false;
  this->m_stepMode = StepperMotor::StepMode::kStepHalf;
  this->m_direction = StepperMotor::Direction::kClockwise;

  this->m_thread_running = false;
  this->m_thread = 0;
  this->m_threaded_step_number = 0;
  this->m_threaded_step_period = 0;
  this->m_callback_function = 0;
}

void StepperMotor::enable(void) {
  if (m_gpio_EN.isValid()) {
    m_gpio_EN.setValue(Gpio::Value::kHigh);
  }
  this->m_enabled = true;
}

void StepperMotor::disable(void) {
  if (m_gpio_EN.isValid()) {
    m_gpio_EN.setValue(Gpio::Value::kLow);
  }
  this->m_enabled = false;
}

void StepperMotor::setDirection(StepperMotor::Direction direction) {
  this->m_direction = direction;
  if (this->m_direction == StepperMotor::Direction::kClockwise) {
    this->m_gpio_DIR.setValue(Gpio::Value::kHigh);
  } else {
    this->m_gpio_DIR.setValue(Gpio::Value::kLow);
  }
}

void StepperMotor::reverseDirection() {
  if (this->m_direction == StepperMotor::Direction::kClockwise) {
    this->setDirection(StepperMotor::Direction::kAnticlockwise);
    this->m_gpio_DIR.setValue(Gpio::Value::kLow);
  } else {
    this->setDirection(StepperMotor::Direction::kClockwise);
    this->m_gpio_DIR.setValue(Gpio::Value::kHigh);
  }
}

void StepperMotor::setStepMode(StepperMotor::StepMode mode) {
  this->m_stepMode = mode;
  if (m_gpio_MODE.getLine()) {
    switch (this->m_stepMode) {
      case kStepFull:
        m_gpio_MODE.setValue(Gpio::Value::kLow);
        break;
      case kStepHalf:
        m_gpio_MODE.setValue(Gpio::Value::kHigh);
        break;
      default:
        m_gpio_MODE.setValue(Gpio::Value::kHigh);
        break;
    }
  }
}

void StepperMotor::setSpeed(float rpm) {
  this->m_speed = rpm;
  float delayPerSec =
      ((60 / rpm) / this->m_stepsPerRevolution);  // delay per step in seconds
  this->m_uSecDelay =
      static_cast<int>(delayPerSec * 1000000);  // in microseconds
}

void StepperMotor::setFrequency(float frequency) {
  this->m_frequency = frequency;
}

void StepperMotor::steps(int numberOfSteps) {
  float delayPerSec = 1 / (m_frequency);
  int sleepDelay = static_cast<int>(delayPerSec * 1000000);

  if (this->isEnabled()) {
    if (numberOfSteps < 0) {
      this->setDirection(StepperMotor::Direction::kAnticlockwise);
      numberOfSteps = -numberOfSteps;
    } else {
      this->setDirection(StepperMotor::Direction::kClockwise);
    }

    for (int i = 0; i < numberOfSteps; i++) {
      if (!this->isEnabled()) {
        break;
      }
      m_gpio_CLK.setValue(Gpio::Value::kHigh);
      std::this_thread::sleep_for(std::chrono::microseconds(kTimeKeepHigh));
      m_gpio_CLK.setValue(Gpio::Value::kLow);
      std::this_thread::sleep_for(std::chrono::microseconds(
          sleepDelay > kTimeKeepHigh ? (sleepDelay - kTimeKeepHigh)
                                     : kTimeKeepHigh));
    }
  }
}

void StepperMotor::step(int numberOfSteps) {
  int sleepDelay = this->m_uSecDelay;

  if (this->isEnabled()) {
    if (numberOfSteps < 0) {
      this->setDirection(StepperMotor::Direction::kAnticlockwise);
      numberOfSteps = -numberOfSteps;
    } else {
      this->setDirection(StepperMotor::Direction::kClockwise);
    }

    for (int i = 0; i < 2 * numberOfSteps; i++) {
      if (!this->isEnabled()) {
        break;
      }
      this->step();
      std::this_thread::sleep_for(
          std::chrono::microseconds(static_cast<int>((sleepDelay) / 2)));
    }
  }
}

void StepperMotor::step() {
  this->m_gpio_CLK.toggleOutput();
}

StepperMotor::~StepperMotor() {}
