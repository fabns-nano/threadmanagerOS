/**
 * @file stepper_motor.h
 * @brief Control a stepper motor using controllers such as
 * L297 or AK23/15F6FN1.8.
 *
 * - \subpage Subsystem: Drive
 *
 * \cite Modified to attend NAMO Control System Equipment.
 *
 */
/** @addtogroup drive */
/** @{ */
#ifndef STEPPERMOTOR_H
#define STEPPERMOTOR_H

#include <memory>
#include "gpio.h"

/**
 * @class StepperMotor
 * @brief A class to control a stepper motor using controllers such as
 *        L297 or AK23/15F6FN1.8.
 *  The class uses 6 GPIOs to control a motor.
 */
class StepperMotor {
 public:
  enum StepMode { kStepFull, kStepHalf, kStepQuarter, kStepEigth };
  enum Direction { kClockwise, kAnticlockwise };

  Gpio m_gpio_CLK;
  Gpio m_gpio_DIR;  // set dir
  Gpio m_gpio_EN;
  Gpio m_gpio_CTRL;
  Gpio m_gpio_RST;
  Gpio m_gpio_MODE;

 private:
  StepMode m_stepMode;
  Direction m_direction;
  float m_speed;
  int m_stepsPerRevolution;
  int m_uSecDelay;
  bool m_asleep;
  bool m_enabled;

  /**
   * @brief Commands a toggle .to the clock pin of L297 controller.
   *
   * @param void.
   * @return void.
   *
   * @note the timing of the clock is controlled by the caller.
   *
   **/
  void step();

 public:
  StepperMotor(int m_gpio_CLK_pin,
               int m_gpio_DIR_pin,
               int m_gpio_EN_pin = -1,
               int m_gpio_CTRL_pin = -1,
               int m_gpio_RST_pin = -1,
               int m_gpio_MODE_pin = -1);

  /**
   * @brief Enable the operation of the L297 controller.
   *
   * @param void.
   * @return void.
   *
   **/
  virtual void enable(void);

  /**
   * @brief Disable the operation of the L297 controller.
   *
   * @param void.
   * @return void.
   *
   **/
  virtual void disable(void);
  virtual bool isEnabled(void) { return this->m_enabled; };

  /**
   * @brief Configure the direction of turn.
   *
   * @param direction: specify the movement direction, either kClockwise
   *        or kAnticlockwise .
   * @return void.
   *
   **/
  virtual void setDirection(StepperMotor::Direction direction);

  /**
   * @brief Reverse the direction of turn.
   *
   * @param void.
   * @return void.
   *
   **/
  virtual void reverseDirection();
  virtual Direction getDirection() { return this->m_direction; }

  /**
   * @brief Configure the switching technique used to drive the motor.
   *
   * @param mode: specify the switching technique, either kStepHalf or
   *kStepFull.
   * @return void.
   *
   **/
  virtual void setStepMode(StepperMotor::StepMode mode);
  virtual StepperMotor::StepMode getStepMode() { return this->m_stepMode; }

  virtual void setStepsPerRevolution(int steps) {
    this->m_stepsPerRevolution = steps;
  }
  virtual int getStepsPerRevolution() { return m_stepsPerRevolution; }

  /**
   * @brief Configure speed of turn.
   *
   * @param rpm: specify the speed of turn, in RPM, as a floating point value.
   * @return void.
   *
   **/
  virtual void setSpeed(float rpm);

  /**
   * @brief Configure frequency.
   *
   * @param hz: frequency in Hz.
   * @return void.
   *
   **/
  void setFrequency(float frequency);

  virtual float getSpeed() { return m_speed; }

  /**
   * @brief Commands a specified number of turns to the L297 controller.
   *
   * @param numberOfSteps: specify the number of turns.
   * @return void.
   *
   * @note blocking implementation and synchronous operation
   *
   **/
  virtual void step(int numberOfSteps);

  /**
   * @brief Commands a specified number of turns to the L297 controller.
   *
   * @param numberOfSteps: specify the number of turns.
   * @return void.
   *
   * @note blocking implementation and synchronous operation
   *
   **/
  virtual void steps(int numberOfSteps);

  virtual ~StepperMotor();

 private:
  bool m_thread_running;
  pthread_t m_thread;
  CallbackType m_callback_function;
  int m_threaded_step_period, m_threaded_step_number;
  float m_frequency;
  friend void* threadedStep(void* value);
};

void* threadedStep(void* value);

#endif /*    sTEPPERMOTOR_H_ */
       /** @} */