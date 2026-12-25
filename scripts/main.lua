metadata = {
    name = "Air glide somethingfrefrer somethingfrefrer somethingfrefrer somethingfrefrer",
    description = "glide through the air 123 123 123 123123123123 123",
    author = "3443e"
}

shared = {
    ["sensitivity"] = types.string
}

function start()
    print(types.float)
    print(shared["sensitivity"])
    print("hello before sleep")
    sleep(2000)
    print("hello after sleep")
    sleep(2000)
    print("holding key")
    holdKey("W")
end

function finish()
    print("done lol")
end