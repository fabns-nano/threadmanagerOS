/*
 * Developed for the NAMO Control System Equipment.
 * Public Description: Development of high technology nanometric scale
 * structural and chemic sample characterization. Innovation, Development, and
 * Research Project developed by:
 *
 * Unidade EMBRAPII UE SENAI CIMATEC
 * http://www.senaicimatec.com.br/en/embrapii/
 *
 * In partnership with:
 *
 * Companhia de Desenvolvimento de Minas Gerais (CODEMGE)
 * http://www.codemge.com.br/
 *
 * Unidade EMBRAPII DCC/UFMG
 * http://www.embrapii.dcc.ufmg.br/
 *
 * See the COPYRIGHT file at the top-level directory of this distribution
 * for details of code ownership.
 */
/**
 * @file picomotor_driver.h
 * @brief This header file contains the means to drive a picomotor.
 *
 * - \subpage Subsystem: System
 *
 * \date Jul 2020
 */
/** @addtogroup system */
/** @{ */
#ifndef PICOMOTOR_DRIVER_H
#define PICOMOTOR_DRIVER_H

#include "stepper_motor.h"

/**
 * @class PicoMotorDriver
 * @brief Class to drive a PicoMotor.
 *
 */
class PicoMotorDriver : public StepperMotor {
 private:
  std::shared_ptr<Gpio> m_gpio_FAULT;

 public:
  PicoMotorDriver(int gpio_DIR, int gpio_CLK, int gpio_EN, int gpio_FAULT = -1);

  //    dummy functions
  virtual void setStepMode(StepperMotor::StepMode mode){};
  virtual StepperMotor::StepMode getStepMode() {
    return this->StepperMotor::StepMode::kStepHalf;
  }

  /**
   * @brief Read the fault indicator pin on the driver.
   *
   * This method returns false if there is no fault.
   *
   * @param void.
   * @return result An bool.
   *
   **/
  virtual bool isFaulty(void);

  virtual ~PicoMotorDriver();
};

#endif /*    pICOMOTOR_DRIVER_H */
       /** @} */