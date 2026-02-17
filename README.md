                                                               Smart Escalator System 

                                                 Dual Independent Escalator Controller — Arduino Uno

The Smart Escalator System v8.0 is a dual escalator simulation system designed for Arduino Uno. The project simulates two independent escalators — one moving upward and one moving downward — with real-time passenger tracking, weight monitoring, speed control, queued direction changes, overload protection, and emergency stop functionality. The system mimics real-world escalator behavior and provides live feedback using LCD displays, LED matrix indicators, and Serial Monitor logging.

Each escalator supports up to 15 passengers at a time. Every passenger has a unique ID and weight (based on keypad input), and the total weight is continuously calculated. A warning is displayed when the weight exceeds 450 kg, and boarding is denied if the total would exceed 500 kg. Existing passengers are not affected by overload attempts, ensuring uninterrupted operation.

Direction can be controlled using keypad commands or a rotary encoder. If passengers are currently on board, direction changes are queued and automatically applied after all passengers exit. Motor speed can be adjusted using a potentiometer between 30 RPM and 120 RPM. However, speed control is locked while passengers are on board. An emergency stop function immediately halts the motor and resumes only when commanded.

The system uses separate control logic for each escalator while sharing the Arduino Uno board resources efficiently through careful pin allocation.



 Pin Connections – Arduino Uno

 1️⃣ Stepper Motor Connections

 UP Escalator Stepper

| Arduino Uno Pin | Connection |
| --------------- | ---------- |
| D2              | IN1        |
| D3              | IN2        |
| D4              | IN3        |
| D5              | IN4        |

 DOWN Escalator Stepper

| Arduino Uno Pin | Connection |
| --------------- | ---------- |
| D6              | IN1        |
| D7              | IN2        |
| D8              | IN3        |
| D9              | IN4        |


 2️⃣ LCD 16x2 (I2C) Connections

 UP LCD (Address 0x27)

| Arduino Uno Pin | Connection |
| --------------- | ---------- |
| A4              | SDA        |
| A5              | SCL        |
| 5V              | VCC        |
| GND             | GND        |

 DOWN LCD (Address 0x26)

| Arduino Uno Pin | Connection   |
| --------------- | ------------ |
| A4              | SDA (Shared) |
| A5              | SCL (Shared) |
| 5V              | VCC          |
| GND             | GND          |


 3️⃣ LED Matrix (MAX7219) Connections

 UP LED Matrix

| Arduino Uno Pin | Connection |
| --------------- | ---------- |
| D11             | DIN        |
| D10             | CS         |
| D13             | CLK        |
| 5V              | VCC        |
| GND             | GND        |

 DOWN LED Matrix

| Arduino Uno Pin | Connection |
| --------------- | ---------- |
| D12             | DIN        |
| D4              | CS         |
| D13             | CLK        |
| 5V              | VCC        |
| GND             | GND        |


 4️⃣ Potentiometer Connections

 UP Potentiometer

| Arduino Uno Pin | Connection |
| --------------- | ---------- |
| A0              | Middle Pin |
| 5V              | Side Pin   |
| GND             | Side Pin   |

 DOWN Potentiometer

| Arduino Uno Pin | Connection |
| --------------- | ---------- |
| A1              | Middle Pin |
| 5V              | Side Pin   |
| GND             | Side Pin   |


 5️⃣ Rotary Encoder Connections (KY-040)

 UP Encoder

| Arduino Uno Pin | Connection |
| --------------- | ---------- |
| D14             | CLK        |
| D15             | DT         |
| D16             | SW         |
| 5V              | VCC        |
| GND             | GND        |

 DOWN Encoder

| Arduino Uno Pin | Connection |
| --------------- | ---------- |
| D17             | CLK        |
| D18             | DT         |
| D19             | SW         |
| 5V              | VCC        |
| GND             | GND        |


 6️⃣ 4x4 Keypad Connections

 UP Keypad

| Arduino Uno Pin | Connection |
| --------------- | ---------- |
| D22–D25         | Rows       |
| D26–D29         | Columns    |

 DOWN Keypad

| Arduino Uno Pin | Connection |
| --------------- | ---------- |
| D30–D33         | Rows       |
| D34–D37         | Columns    |


