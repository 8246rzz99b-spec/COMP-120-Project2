# Simon Says | Arduino Memory Game

**COMP 120 · Project 2 · Barsin (solo project)**

I built a two-button memory game in Tinkercad using an Arduino Uno. The red LED means **left** and the green LED means **right**. The game starts with one flash. Each time you repeat the sequence correctly, you hear a success sound and the next round adds one more flash.

[Open the Simon Says circuit in Tinkercad](https://www.tinkercad.com/things/3Gl8XcGmQUb/editel?returnTo=%2Fdashboard)

![Tinkercad simulation showing the Arduino Uno connected to the red and green LEDs, two pushbuttons, and a piezo speaker](images/tinkercad.jpg)

## How to play

1. Open the Tinkercad circuit and click **Start Simulation**. The speaker plays three rising notes.
2. Watch the whole sequence. Each LED stays on for **250 milliseconds**, with a short pause so you can see two flashes of the same colour.
3. Click and release the matching buttons in order. For example, if you see **red, red, green**, press **left, left, right**. Release the left button between the first two presses.
4. You have **three seconds for each move**. A correct sequence plays two rising notes and advances the level. A wrong button or both buttons together plays an error note. A mistake or a timeout ends the game with a descending tune.

Press the Uno’s **RESET** button to play again. To follow the game in text, open the **Serial Monitor**. It shows the level, the expected sequence, and your presses.

## Parts and wiring

I used an Arduino Uno R3, a breadboard, two LEDs, two 330 Ω resistors, two pushbuttons, a passive piezo speaker, and jumper wires. For a physical build, use a USB cable to upload the sketch and power the Uno.

| Part | Connection |
| --- | --- |
| Red LED (left) | D8 → 330 Ω resistor → LED anode (long leg). Connect the cathode to GND. |
| Green LED (right) | D9 → 330 Ω resistor → LED anode. Connect the cathode to GND. |
| Left button | D2 → button → GND when pressed. |
| Right button | D3 → button → GND when pressed. |
| Piezo speaker | Positive terminal to D10, negative terminal to GND. |
| Breadboard ground rail | Connect the rail to an Uno GND pin. |

The buttons use the Uno’s internal pull-up resistors. A released button reads `HIGH`. Pressing it connects the input to ground, so it reads `LOW`. Leave A0 unconnected because the sketch samples it when choosing a starting value for the sequence.

![Pin-by-pin wiring diagram for the LEDs, pushbuttons, and speaker](images/wiring.png)

**Physical circuit photo:** Pending.
<!-- Once available, add images/hardware.jpg and replace the line above with:
![My assembled Simon Says circuit](images/hardware.jpg)
-->

## Run the sketch on an Uno

1. Wire the circuit as shown with USB disconnected, then connect the Uno to your computer.
2. Open [comp120_project2.ino](comp120_project2.ino) in the Arduino IDE. Select **Arduino Uno** and the USB port for your board.
3. Click **Upload**. The intro tune signals that the game has started. If you use the Serial Monitor, set it to **9600 baud**.

## How the code works

| Function | Its job in the game |
| --- | --- |
| `playGame()` | Starts at level 1, displays the sequence, checks the answer, and chooses the success or game-over sound. |
| `fillSequence()` and `displaySequence()` | Store moves in an array as 0 (left) or 1 (right), then flash the matching LEDs. |
| `buttonState()` and `waitForPress()` | Read the buttons and time each move. A reading must stay steady for 20 ms, and a held button counts only once. |
| `checkSequence()` | Compares each press with the move at the same position and ends the round on the first mistake or timeout. |

**How does the game remember earlier levels?** It keeps one random seed for the whole game. Starting from that seed produces the same moves in the same order. If level 3 is left, right, left, level 4 starts with those three moves and reveals one more. The sketch handles the sequence in blocks of 32, so level 33 uses the same small array twice.

## What I tested in Tinkercad

| Check | Result |
| --- | --- |
| Press the matching left or right button in level 1 | Both buttons registered in separate runs. A correct press advanced the game to level 2. |
| Press the opposite button | The Serial Monitor showed the incorrect press and the game ended. |
| Let the three-second response window expire | The Serial Monitor reported a timeout and the game ended. |
