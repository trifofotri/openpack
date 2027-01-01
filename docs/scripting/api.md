# API reference

Functions and globals that OP makes available to Lua scripts. None of these functions return a value.

| Function                                  | Description                                       |
| ------------------------------------------| ------------------------------------------------- |
| [`print(message)`](#printmessage)         | Writes a message to the log                       |
| [`sleep(ms)`](#sleepms)                   | Pauses the script                                 |
| [`holdKey(key)`](#holdkeykey)             | Holds a key down (Refer to the [key list](keys.md).) |
| [`releaseKey(key)`](#releasekeykey)       | Releases a held key (Refer to the [key list](keys.md).) |
| [`moveMouse(dx, dy)`](#movemousedx-dy)    | Moves the mouse relative to its current position  |
| [`moveMouseAbs(x, y)`](#movemouseabsx-y)  | Moves the mouse to a position                     |
| [`freezeGame()`](#freezegame)             | Freezes the game                                  |
| [`resumeGame()`](#resumegame)             | Unfreezes the game                                |

## Logging

### `print(message)`

Writes `message` to the log with the prefix `Lua: `. This replaces Lua's built-in `print`.

| Parameter | Type | Description |
| --------- | ---- | ----------- |
| `message` | string or number | The text to log |

Only the first argument is logged. To log several values, join them with `..`. Don't pass `nil`, booleans or tables directly.

```lua
print("speed: " .. 5)
```

## Timing

### `sleep(ms)`

Pauses script execution for the given time.

| Parameter      | Type    | Description |
| -------------- | ---     | --- |
| `ms`           | integer | Duration in milliseconds |

```lua
sleep(500) -- half a second
```

## Keyboard

### `holdKey(key)`

Presses a key and keeps it held until `releaseKey` is called.

| Parameter      | Type   | Description |
| -------------- | ------ | --- |
| `key`          | string | Key name, such as `"W"` |

### `releaseKey(key)`

Releases a key.

| Parameter      | Type   | Description |
| -------------- | ------ | --- |
| `key`          | string | Key name, such as `"W"` |

```lua
holdKey("W")
sleep(1000)
releaseKey("W")
```

> **Note:** OP does not release held keys automatically.
## Mouse

### `moveMouse(dx, dy)`

Moves the mouse relative to its current position.

| Parameter      | Type    | Description |
| -------------- | ------- | --- |
| `dx`           | integer | Horizontal offset |
| `dy`           | integer | Vertical offset |

```lua
moveMouse(100, 0)
```

### `moveMouseAbs(x, y)`

Moves the mouse to an absolute position.

| Parameter     | Type    | Description |
| ------------- | ------- | --- |
| `x`           | integer | Horizontal position |
| `y`           | integer | Vertical position |

```lua
moveMouseAbs(960, 540)
```

## Game control

### `freezeGame()`

Freezes ROBLOX.

### `resumeGame()`

Unfreezes ROBLOX.

```lua
freezeGame()
sleep(200)
resumeGame()
```

> **Note:** PLEASE Always call `resumeGame()` after `freezeGame()`.

## Clipboard

### `setClipboard(string)`

Self-explanatory.

| Parameter      | Type    | Description |
| -------------- | ------- | -------------------------------------------------- |
| `string`       | string  | The string you want to set the user's clipboard to |


### `pasteClipboard()`

Self-explanatory. Presses LCtrl+V.

## Types

The global `types` table is used to declare [shared variables](#shared-variables).

| Constant       | Meaning        |
| ---------------| -------------- |
| `types.int`    | Whole number   |
| `types.float`  | Decimal number |
| `types.string` | Text           |
| `types.bool`   | A boolean      |

## Shared variables

Declare each setting in the `shared` table with its type, then read its value by name.

```lua
shared = {
    ["sensitivity"] = types.float
}

function start()
    print("sensitivity: " .. shared["sensitivity"])
end
```