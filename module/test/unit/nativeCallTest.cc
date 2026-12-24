#include "test/common/dep.hpp"
#include <cstdarg>
#include <cstdint>
#include <cstring>

using namespace by;
using namespace std;

namespace {
    struct point2 {
        int32_t x;
        int32_t y;
    };

    struct mixed {
        int8_t a;
        double b;
        int16_t c;
        point2 d;
    };

    struct tiny {
        int8_t a;
        int8_t b;
        int8_t c;
    };

    struct doubles {
        double a;
        double b;
        double c;
    };

    extern "C" {
        int32_t addInt(int32_t a, int32_t b) { return a + b; }

        int8_t negate8(int8_t a) { return -a; }

        uint8_t max8() { return 255; }

        uint32_t max32() { return UINT32_MAX; }

        bool isEven(int32_t a) { return a % 2 == 0; }

        float halfFloat(float a) { return a / 2; }

        double manyArgs(int32_t a, double b, int64_t c, float d, uint8_t e, int32_t f, int32_t g, int32_t h, int32_t i,
            int16_t j, double k) {
            return a + b + c + d + e + f + g + h + i + j + k;
        }

        void store(int32_t* to, int32_t val) { *to = val; }

        point2 swapPoint(point2 it) { return {it.y, it.x}; }

        tiny rotateTiny(tiny it) { return {it.b, it.c, it.a}; }

        doubles doubleAll(doubles it) { return {it.a * 2, it.b * 2, it.c * 2}; }

        mixed bumpMixed(mixed it) {
            return {
                (int8_t) (it.a + 1), it.b + 1, (int16_t) (it.c + 1), {it.d.x + 1, it.d.y + 1}
            };
        }

        double sumVariadic(int32_t count, ...) {
            va_list va;
            va_start(va, count);
            double sum = 0;
            for(int32_t n = 0; n < count; n++)
                sum += va_arg(va, double);
            va_end(va);
            return sum;
        }

        int32_t applyTwice(int32_t (*callback)(int32_t), int32_t val) { return callback(callback(val)); }

        int32_t apply8(int8_t (*callback)(int8_t), int8_t val) { return callback(val); }

        double applyFloat(float (*callback)(float, double)) { return callback(1.5f, 2.25); }

        point2 applyPoint(point2 (*callback)(point2)) { return callback({3, 4}); }
    }

    template <typename Ret, typename... Args> Ret invoke(const nativeCall& sig, void* func, Args... args) {
        Ret ret{};
        void* ptrs[] = {&args..., nullptr};
        EXPECT_TRUE(sig.call(func, &ret, ptrs));
        return ret;
    }

    nativeType makePoint() { return nativeType::makeStruct({nativeType::SINT32, nativeType::SINT32}); }
} // namespace

TEST(nativeTypeTest, scalars) {
    ASSERT_EQ(nativeType(nativeType::SINT8).getSize(), 1);
    ASSERT_EQ(nativeType(nativeType::FLT64).getSize(), 8);
    ASSERT_EQ(nativeType(nativeType::PTR).getSize(), sizeof(void*));
    ASSERT_EQ(nativeType().getKind(), nativeType::NONE);
    ASSERT_EQ(nativeType().getSize(), 0);
    ASSERT_TRUE(nativeType().isValid());
}

TEST(nativeTypeTest, structHasTheLayoutOfC) {
    nativeType it = nativeType::makeStruct({nativeType::SINT8, nativeType::FLT64, nativeType::SINT16, makePoint()});
    ASSERT_TRUE(it.isValid());
    ASSERT_EQ(it.getSize(), sizeof(mixed));
    ASSERT_EQ(it.getAlign(), alignof(mixed));
    ASSERT_EQ(it.getOffsets(),
        vector<ncnt>({offsetof(mixed, a), offsetof(mixed, b), offsetof(mixed, c), offsetof(mixed, d)}));
}

TEST(nativeCallTest, fieldsLiveAsLongAsTheStruct) {
    vector<nativeType> fields = {nativeType::makeStruct({nativeType::FLT32, nativeType::FLT32}), nativeType::FLT32};
    nativeType outer = nativeType::makeStruct(fields);
    fields.clear();
    vector<nativeType> others(8, makePoint()); // reuses what was released.
    ASSERT_TRUE(nativeCall(outer, {outer}).isValid());
}

TEST(nativeTypeTest, invalidOnesNegative) {
    ASSERT_FALSE(nativeType::makeStruct({}).isValid());
    ASSERT_FALSE(nativeType::makeStruct({nativeType::NONE}).isValid());
    ASSERT_FALSE(nativeType(nativeType::STRUCT).isValid());
    ASSERT_FALSE(nativeType::makeStruct({nativeType::SINT8, nativeType::makeStruct({})}).isValid());
}

TEST(nativeCallTest, integers) {
    ASSERT_TRUE(nativeCall::isSupported());
    nativeCall add(nativeType::SINT32, {nativeType::SINT32, nativeType::SINT32});
    ASSERT_EQ(invoke<int32_t>(add, (void*) &addInt, -5, 3), -2);
    ASSERT_EQ(invoke<int8_t>(nativeCall(nativeType::SINT8, {nativeType::SINT8}), (void*) &negate8, (int8_t) 5), -5);
    ASSERT_EQ(invoke<uint8_t>(nativeCall(nativeType::UINT8, {}), (void*) &max8), 255);
    ASSERT_EQ(invoke<uint32_t>(nativeCall(nativeType::UINT32, {}), (void*) &max32), UINT32_MAX);
    nativeCall even(nativeType::BOOL8, {nativeType::SINT32});
    ASSERT_TRUE(invoke<bool>(even, (void*) &isEven, 4));
    ASSERT_FALSE(invoke<bool>(even, (void*) &isEven, 5));
}

TEST(nativeCallTest, floatsAndMoreArgsThanRegisters) {
    ASSERT_EQ(invoke<float>(nativeCall(nativeType::FLT32, {nativeType::FLT32}), (void*) &halfFloat, 5.0f), 2.5f);

    nativeCall many(nativeType::FLT64,
        {nativeType::SINT32, nativeType::FLT64, nativeType::SINT64, nativeType::FLT32, nativeType::UINT8,
            nativeType::SINT32, nativeType::SINT32, nativeType::SINT32, nativeType::SINT32, nativeType::SINT16,
            nativeType::FLT64});
    ASSERT_EQ(invoke<double>(many, (void*) &manyArgs, (int32_t) 1, 2.5, (int64_t) 1 << 40, 4.5f, (uint8_t) 200,
                  (int32_t) 6, (int32_t) 7, (int32_t) 8, (int32_t) 9, (int16_t) -10, 11.25),
        manyArgs(1, 2.5, (int64_t) 1 << 40, 4.5f, 200, 6, 7, 8, 9, -10, 11.25));
}

TEST(nativeCallTest, voidReturn) {
    int32_t to = 0;
    int32_t* ptr = &to;
    int32_t val = 77;
    void* args[] = {&ptr, &val};
    ASSERT_TRUE(
        nativeCall(nativeType::NONE, {nativeType::PTR, nativeType::SINT32}).call((void*) &store, nullptr, args));
    ASSERT_EQ(to, 77);
}

TEST(nativeCallTest, structByValue) {
    nativeType point = makePoint();
    point2 swapped = invoke<point2>(nativeCall(point, {point}), (void*) &swapPoint, point2{1, 2});
    ASSERT_EQ(swapped.x, 2);
    ASSERT_EQ(swapped.y, 1);

    nativeType tinyType = nativeType::makeStruct({nativeType::SINT8, nativeType::SINT8, nativeType::SINT8});
    tiny rotated = invoke<tiny>(nativeCall(tinyType, {tinyType}), (void*) &rotateTiny, tiny{1, 2, 3});
    ASSERT_EQ(rotated.a, 2);
    ASSERT_EQ(rotated.c, 1);

    nativeType doublesType = nativeType::makeStruct({nativeType::FLT64, nativeType::FLT64, nativeType::FLT64});
    doubles doubled = invoke<doubles>(nativeCall(doublesType, {doublesType}), (void*) &doubleAll, doubles{1, 2, 3});
    ASSERT_EQ(doubled.a, 2);
    ASSERT_EQ(doubled.c, 6);

    nativeType mixedType = nativeType::makeStruct({nativeType::SINT8, nativeType::FLT64, nativeType::SINT16, point});
    mixed bumped = invoke<mixed>(nativeCall(mixedType,
                                     {
                                         mixedType
    }),
        (void*) &bumpMixed, mixed{1, 2.5, 3, {4, 5}});
    ASSERT_EQ(bumped.a, 2);
    ASSERT_EQ(bumped.b, 3.5);
    ASSERT_EQ(bumped.c, 4);
    ASSERT_EQ(bumped.d.y, 6);
}

TEST(nativeCallTest, ignoreReturnedStruct) {
    nativeType doublesType = nativeType::makeStruct({nativeType::FLT64, nativeType::FLT64, nativeType::FLT64});
    doubles arg{1, 2, 3};
    void* args[] = {&arg};
    ASSERT_TRUE(nativeCall(doublesType, {doublesType}).call((void*) &doubleAll, nullptr, args));
}

TEST(nativeCallTest, variadic) {
    nativeCall sig(nativeType::FLT64, {nativeType::SINT32, nativeType::FLT64, nativeType::FLT64}, 1);
    ASSERT_TRUE(sig.isValid());
    ASSERT_EQ(invoke<double>(sig, (void*) &sumVariadic, (int32_t) 2, 1.25, 2.5), 3.75);
}

TEST(nativeCallTest, invalidOnesNegative) {
    ASSERT_FALSE(nativeCall(nativeType::SINT32, {nativeType::NONE}).isValid());
    ASSERT_FALSE(nativeCall(nativeType::SINT32, {nativeType::SINT32}, 2).isValid());
    ASSERT_FALSE(nativeCall(nativeType::SINT32, {nativeType::NONE}).call((void*) &addInt, nullptr, nullptr));
    ASSERT_FALSE(nativeCall(nativeType::NONE, {}).call(nullptr, nullptr, nullptr));
}

TEST(nativeClosureTest, calledFromC) {
    int32_t bias = 10;
    nativeClosure it(nativeCall(nativeType::SINT32, {nativeType::SINT32}),
        [&](void* ret, void** args) { *(int32_t*) ret = *(int32_t*) args[0] - bias; });
    ASSERT_TRUE(it.getAddr());
    ASSERT_EQ(applyTwice((int32_t(*)(int32_t)) it.getAddr(), 5), -15);

    bias = 1;
    nativeCall outer(nativeType::SINT32, {nativeType::PTR, nativeType::SINT32});
    ASSERT_EQ(invoke<int32_t>(outer, (void*) &applyTwice, it.getAddr(), (int32_t) 5), 3);
}

TEST(nativeClosureTest, smallAndFloatingReturns) {
    nativeClosure narrow(nativeCall(nativeType::SINT8, {nativeType::SINT8}),
        [](void* ret, void** args) { *(int8_t*) ret = -*(int8_t*) args[0]; });
    ASSERT_EQ(apply8((int8_t(*)(int8_t)) narrow.getAddr(), 7), -7);

    nativeClosure floating(nativeCall(nativeType::FLT32, {nativeType::FLT32, nativeType::FLT64}),
        [](void* ret, void** args) { *(float*) ret = *(float*) args[0] + (float) *(double*) args[1]; });
    ASSERT_EQ(applyFloat((float (*)(float, double)) floating.getAddr()), 3.75);
}

TEST(nativeClosureTest, structByValue) {
    nativeClosure it(nativeCall(makePoint(), {makePoint()}), [](void* ret, void** args) {
        const point2& arg = *(const point2*) args[0];
        point2 res{arg.x * 10, arg.y * 10};
        memcpy(ret, &res, sizeof(res));
    });
    point2 res = applyPoint((point2(*)(point2)) it.getAddr());
    ASSERT_EQ(res.x, 30);
    ASSERT_EQ(res.y, 40);
}

TEST(nativeClosureTest, manyOnesAreAlive) {
    vector<unique_ptr<nativeClosure>> all;
    nativeCall sig(nativeType::SINT32, {nativeType::SINT32});
    for(int32_t n = 0; n < 1000; n++)
        all.emplace_back(
            new nativeClosure(sig, [n](void* ret, void** args) { *(int32_t*) ret = *(int32_t*) args[0] + n; }));
    for(int32_t n = 0; n < 1000; n++)
        ASSERT_EQ(((int32_t(*)(int32_t)) all[n]->getAddr())(1), n + 1);
}

TEST(nativeClosureTest, invalidSignatureNegative) {
    nativeClosure it(nativeCall(nativeType::NONE, {nativeType::NONE}), [](void*, void**) {});
    ASSERT_FALSE(it.getAddr());
}

TEST(nativeTypeTest, makeInt) {
    ASSERT_EQ(nativeType::makeInt(1, true).getKind(), nativeType::SINT8);
    ASSERT_EQ(nativeType::makeInt(1, false).getKind(), nativeType::UINT8);
    ASSERT_EQ(nativeType::makeInt(2, true).getKind(), nativeType::SINT16);
    ASSERT_EQ(nativeType::makeInt(4, false).getKind(), nativeType::UINT32);
    ASSERT_EQ(nativeType::makeInt(8, true).getKind(), nativeType::SINT64);
}
