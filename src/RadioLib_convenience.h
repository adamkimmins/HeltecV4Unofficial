/*
 * MIT License
 *
 * Copyright (c) 2024 Rop Gonggrijp
 *
 * Based on heltec_unofficial.h by Rop Gonggrijp
 * https://github.com/ropg/heltec_esp32_lora_v3
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

#ifndef RadioLib_convenience_h
#define RadioLib_convenience_h

// Macros should also work on minimal platforms, so can't use Serial.printf()

/**
 * This allows for checking the off button, or whatever else the user wants to
 * do during a halt.
*/
#ifndef RADIOLIB_DO_DURING_HALT
  #define RADIOLIB_DO_DURING_HALT delay(10)
#endif

extern int16_t _radiolib_status;

/**
 * @brief Convenience macro for issuing a RadioLib command. This convenience
 *        macro can only be used for functions that return a status code.
 * @param action The RadioLib command to issue
*/
#define RADIOLIB(action) \
  _radiolib_status = action; \
  Serial.print("[RadioLib] "); \
  Serial.print(#action); \
  Serial.print(" returned "); \
  Serial.print(_radiolib_status); \
  Serial.print(" ("); \
  Serial.print(radiolib_result_string(_radiolib_status)); \
  Serial.println(")"); 

/**
 * @brief Convenience macro for issuing a RadioLib command and halting the
 *        program if the command fails. This convenience macro can only be used
 *        for RadioLib functions that return a status code.
 * @param action The RadioLib command to issue
*/
#define RADIOLIB_OR_HALT(action) \
  RADIOLIB(action); \
  if (_radiolib_status != RADIOLIB_ERR_NONE) { \
    Serial.println("[RadioLib] Halted"); \
    while (true) { \
        RADIOLIB_DO_DURING_HALT; \
    } \
  }

/**
 * @brief Short textual representation for a few common RadioLib status codes
 *        (e.g. "ERR_CHIP_NOT_FOUND".) Returns lookup URL for all others.
 * @param result The returned status code from RadioLib
 */
String radiolib_result_string(const int16_t result);

#endif
