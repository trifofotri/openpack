metadata = {
    name = "main2",
    description = "glide through the air 123 123 123 123123123123 123",
    author = "3443e"
}

shared = {
    ["camfix"] = types.bool
}

function start()
    if (shared["camfix"]) then
        print("camfix : yes")
    else
        print("camfix : no")
    end    
end