# Grit Editor User Manual

This documentation serves as your guide on how to use the grit-text editor.

## grit editor layout
![Grit Editor Showcase Layout](grit_showcase.png)

1. The text editing canvas for your file
2. Command input line (~), command output line (~out:)
3. Status bar, which shows the file you're currently working with, what mode you're in, what line and column you're in, and whether code mode is on or off

## The 3 Editor Modes

There are 3 editor modes in grit: **INSERT**, **COMMAND**, and **FIND**. Let's quickly go over what these modes do:

* **INSERT Mode:** Edit your text naturally, just like in any other standard text editor.
* **COMMAND Mode:** Type commands that appear next to the tilde (`~`) at the bottom of your screen. You can see all the supported commands in the section below.
* **FIND Mode:** Easily view and jump through lines in your file that contain a specific target word.

### File Handling Basics:
* grit allows you to edit any type of text file — whether it's a programming language source file (`.c`, `.java`), a markup file (`.md`), or a normal text document.
* When you run `./grit [file]`, the editor checks if the file exists. If it does, it opens it; if it doesn't, it creates a new one (defaulting to `.txt` if no extension is provided).

---

## ⚙️ Command Directory

Commands are essential to navigating grit. To enter **COMMAND** mode, press the `ESC` key. Once pressed, two new lines will appear at the bottom of your screen:
1. A tilde (`~`) line where you type your commands.
2. An output line (`~out:`) which displays the output for the command you ran.

### Currently Supported Commands:

* **`wr`** -> **Write File:** Writes the current text in your editor to the file you're working with. Think of this as your manual "Save" function for your files, as there is no autosave in grit.
* **`wq`** -> **Write & Quit:** Saves your changes to the file and instantly exits the program.
* **`quit`** -> **Quit:** Exits the editor immediately *without saving*. Good if you opened the wrong file by mistake.
* **`ins`** -> **Enter Insert Mode:** Switches the editor back to INSERT mode from COMMAND mode, hiding the command lines so you can resume editing.
* **`jump`** -> **Line Navigation:** Allows you to jump straight to a specific line in your file. 
  * *Usage:* `jump row:column` (where row and column must be positive, non-zero integers). 
  * *Note:* If the column is larger than the destination row, your cursor will snap to the end of that row. However, your row number must not exceed the total line count of the file. Use `ins` right after jumping to continue editing on the new line.
* **`find`** -> **Word Search:** Goes through your file and searches for matching lines.
  * *Usage:* `find [searchFlag] [target]` (where searchFlag can be `first`, `last`, or `all`, and target is the searchable word). For example: `find all dog`.
  * *Navigation inside FIND mode:* Once triggered, use the following keys to navigate through all the matches:
    * `[A]` -> Move to the previous matching line.
    * `[D]` -> Move to the next matching line.
    * `[C]` -> Return to COMMAND mode.
    * `[I]` -> Enter INSERT mode directly at the beginning of the line you are looking at.
  * ☝🏻 **Noteworthy With Find:**
    * **Multi-word limitation:** grit currently parses commands by splitting them on every space. Searching `find all adorable dogs` will search for all lines with the word "adorable", not the full phrase. This will be fixed in future versions.
    * **Active Cursor:** Your cursor actually follows as you navigate through matching lines. Pressing `[I]` places your cursor right at the beginning of the line you're looking at.
    * **Case Sensitivity:** Searching is strictly case-sensitive (`Dog` will not match `dog`). Substrings are also matched (searching for `cat` will bring up lines with words like `catapult`).
* **`set`** -> **Set Editor Setting:** Modifies editor settings on the fly. Currently only handles toggling `codemode` (on/off), which, for example, auto-inserts matching parentheses `()`, curly braces `{}`, and multi-line comments `/**/`.