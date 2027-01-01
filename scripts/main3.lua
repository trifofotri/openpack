metadata = {
    name = "main3",
    description = "glide through the air 123 123 123 123123123123 123",
    author = "3443e"
}

shared = {
    ["sensibility"] = types.float
}

function start()
    inputSequence("/E DANCE2", 1, 16)
    sleep(2000)
    type("/E DANCE2", 1, 16)
    setClipboard("/e dance2")
end