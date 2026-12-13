function start()
    registerFunction("run-test-color", run_test)
end

function run_test()
    do
        assert(type(Color.new) == "function")
        assert(type(Color) == "table")

        ---@type Color
        local color = Color.new()

        assert(type(color) == "userdata",
            "Color should be a userdata in Lua")

        assert(type(color.r) == "number")
        assert(type(color.g) == "number")
        assert(type(color.b) == "number")
        assert(type(color.a) == "number")
    end

    do
        ---@type Color
        local color = Color.new(5, 5, 5)

        assert(type(color) == "userdata",
            "Color should be a userdata in Lua")

        assert(
            color.r == 5 and
            color.g == 5 and
            color.b == 5,
            "Expected to be the same values in Color"
        )
    end
end