function start()
    registerFunction("run-test-vector2", run_test)
end

local function assert_near(actual, expected, message)
    assert(
        math.abs(actual - expected) < 0.0001,
        message or ("Expected " .. expected .. ", got " .. actual)
    )
end

local function assert_vec(vec, x, y, message)
    assert(type(vec) == "userdata", (message or "Vector2") .. " should be userdata")
    assert_near(vec.x, x, (message or "Vector2") .. ".x mismatch")
    assert_near(vec.y, y, (message or "Vector2") .. ".y mismatch")
end

function run_test()
    -- Constructor tests
    do
        assert(type(Vector2) == "table")
        assert(type(Vector2.new) == "function")

        local vec = Vector2.new()

        assert(type(vec) == "userdata", "Vector2.new() should return userdata")
        assert(type(vec.x) == "number", "Vector2.x should be a number")
        assert(type(vec.y) == "number", "Vector2.y should be a number")
    end

    do
        local vec = Vector2.new(5, 10)
        assert_vec(vec, 5, 10, "Vector2.new(x, y)")
    end

    -- Setter tests
    do
        local vec = Vector2.new()

        vec:set(5, 10)
        assert_vec(vec, 5, 10, "Vector2:set")

        vec:set(-3, 7)
        assert_vec(vec, -3, 7, "Vector2:set")
    end

    do
        local vec = Vector2.new(1, 2)
        local other = Vector2.new(10, 20)

        vec:setVec(other)
        assert_vec(vec, 10, 20, "Vector2:setVec")

        other:set(30, 40)
        assert_vec(vec, 10, 20, "Vector2:setVec should copy values")
    end

    -- Move tests
    do
        local vec = Vector2.new(5, 10)
        local diff = Vector2.new(2, 3)

        vec:move(diff)
        assert_vec(vec, 7, 13, "Vector2:move")

        vec:move(Vector2.new(-2, -3))
        assert_vec(vec, 5, 10, "Vector2:move negative")
    end

    -- Length tests
    do
        local vec = Vector2.new(3, 4)

        assert_near(vec:length(), 5, "Vector2:length")
    end

    do
        local vec = Vector2.new(0, 0)

        assert_near(vec:length(), 0, "Zero vector length")
    end

    -- Distance tests
    do
        local a = Vector2.new(0, 0)
        local b = Vector2.new(3, 4)

        assert_near(a:distance(b), 5, "Vector2:distance")
        assert_near(b:distance(a), 5, "Vector2:distance should be symmetric")
    end

    -- Normalization tests
    do
        local vec = Vector2.new(3, 4)
        local normalized = vec:normalized()

        assert_vec(normalized, 0.6, 0.8, "Vector2:normalized")
        assert_near(normalized:length(), 1, "Normalized vector should have unit length")

        -- Ensure normalized() does not modify the original vector.
        assert_vec(vec, 3, 4, "normalized() should not modify original")
    end

    do
        local vec = Vector2.new(0, 0)
        local normalized = vec:normalized()

        assert(type(normalized) == "userdata", "Zero normalization should return userdata")
        assert_near(normalized:length(), 0, "Zero vector normalization")
    end

    -- Dot product tests
    do
        local a = Vector2.new(2, 3)
        local b = Vector2.new(4, 5)

        assert_near(a:dot(b), 23, "Vector2:dot")

        assert_near(a:dot(Vector2.new(0, 0)), 0, "Dot product with zero vector")
    end

    -- Addition tests
    do
        local a = Vector2.new(2, 3)
        local b = Vector2.new(4, 5)

        local result = a + b
        assert_vec(result, 6, 8, "Vector2.__add")

        assert_vec(a, 2, 3, "__add should not modify left operand")
        assert_vec(b, 4, 5, "__add should not modify right operand")
    end

    -- Subtraction tests
    do
        local a = Vector2.new(7, 9)
        local b = Vector2.new(2, 3)

        local result = a - b
        assert_vec(result, 5, 6, "Vector2.__sub")

        assert_vec(a, 7, 9, "__sub should not modify left operand")
        assert_vec(b, 2, 3, "__sub should not modify right operand")
    end

    -- Multiplication tests
    do
        local vec = Vector2.new(2, 3)

        local result = vec * 3
        assert_vec(result, 6, 9, "Vector2.__mul")

        assert_vec(vec, 2, 3, "__mul should not modify original")
    end

    do
        local vec = Vector2.new(2, 3)

        local result = vec * 0
        assert_vec(result, 0, 0, "Vector2.__mul by zero")
    end

    -- Division tests
    do
        local vec = Vector2.new(6, 9)

        local result = vec / 3
        assert_vec(result, 2, 3, "Vector2.__div")

        assert_vec(vec, 6, 9, "__div should not modify original")
    end

    -- Combined operations
    do
        local a = Vector2.new(2, 3)
        local b = Vector2.new(4, 5)

        local result = (a + b) * 2 - Vector2.new(1, 1)
        assert_vec(result, 11, 15, "Combined vector operations")
    end
end