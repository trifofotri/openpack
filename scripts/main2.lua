metadata = {
    name = "main2",
    description = "glide through the air 123 123 123 123123123123 123",
    author = "3443e"
}

shared = {
    ["sensitivity"] = types.string
}

function start()
    moveMouse(-10000, -10000)
    sleep(2000)
    moveMouseAbs(683, 384)
    print("moved")
    print("freezing roblox")
    freezeGame();
    sleep(2000)
    print("resuming roblox")
    resumeGame();
end