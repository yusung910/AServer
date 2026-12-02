#pragma once
#include "Types.h"

#pragma region TypeList

template<typename... T>
struct TypeList;

template<typename T, typename U>
struct TypeList<T, U>
{
    using Head = T;
    using Tail = U;
};


template<typename T, typename... U>
struct TypeList<T, U...>
{
    using Head = T;
    using Tail = TypeList<U...>;
};

#pragma endregion

#pragma region Length
template<typename T>
struct Length;

template<>
struct Length<TypeList<>>
{
    enum { value = 0 };
};

template<typename T, typename... U>
struct Length<TypeList<T, U...>>
{
    enum { value = 1 + Length<TypeList<U...>>::value };
};
#pragma endregion

#pragma region TypeAt
template<typename TL, int32 index>
struct TypeAt;

template<typename Head, typename... Tail>
struct TypeAt<TypeList<Head, Tail...>, 0>
{
    using Result = Head;
};

template<typename Head, typename... Tail, int32 index>
struct TypeAt<TypeList<Head, Tail...>, index>
{
    using Result = typename TypeAt < TypeList<Tail...>, index - 1>::Result;
};
#pragma endregion

#pragma region IndexOf
template<typename TL, typename T>
struct IndexOf;

template<typename... Tail, typename T>
struct IndexOf<TypeList<T, Tail...>, typename T>
{
    enum { value = 0 };
};

template<typename T>
struct IndexOf<TypeList<>, T>
{
    enum { value = -1 };
};

template<typename Head, typename... Tail, typename T>
struct IndexOf<TypeList<Head, Tail...>, T>
{
private:
    enum { temp = IndexOf<TypeList<Tail...>, T> ::value };
public:
    enum { value = (temp == -1) ? -1 : temp + 1 };
};
#pragma endregion

#pragma region Conversion
template <typename From, typename To>
class Conversion
{
private:
    using Small = __int8;
    using Big = __int32;
    static Small Test(const To&) { return 0; }
    static Big Test(...) { return 0; }
    static From MakeFrom(...) { return 0; }

public:
    enum
    {
        exists = sizeof(Test(MakeFrom())) == sizeof(Small)
    };

};

#pragma endregion

#pragma region TypeCast

template<int32 V>
struct IntToType
{
    enum { value = V };
};

template<typename TL>
class TypeConversion
{
public:
    enum
    {
        length = Length<TL>::value
    };

    TypeConversion()
    {
        MakeTable(IntToType<0>(), IntToType<0>());
    }

    template<int32 i, int32 j>
    static void MakeTable(IntToType<i>, IntToType<j>)
    {
        using FromType = typename TypeAt<TL, i>::Result;
        using ToType = typename TypeAt<TL, j>::Result;

        if (Conversion<const FromType*, const ToType*>::exists)
            s_arrConvert[i][j] = true;
        else
            s_arrConvert[i][j] = false;


        MakeTable(IntToType<i>(), IntToType<j + 1>());
    }


    template<int32 i>
    static void MakeTable(IntToType<i>, IntToType<length>)
    {
        MakeTable(IntToType<i + 1>(), IntToType<0>());
    }

    template<int j>
    static void MakeTable(IntToType<length>, IntToType<j>)
    {

    }

    static inline bool CanConvert(int32 iFrom, int32 iTo)
    {
        static TypeConversion s_cConversion;
        return s_arrConvert[iFrom][iTo];
    }

public:
    static bool s_arrConvert[length][length];
};

template<typename TL>
bool TypeConversion<TL>::s_arrConvert[length][length];

template<typename To, typename From>
To TypeCast(From* pPtr)
{
    if (pPtr == nullptr)
        return nullptr;

    using TL = typename From::TL;

    if (TypeConversion<TL>::CanConvert(pPtr->m_iTypeID, IndexOf<TL, std::remove_pointer_t<To>>::value))
        return static_cast<To>(pPtr);

    return nullptr;
}

template<typename To, typename From>
std::shared_ptr<To> TypeCast(std::shared_ptr<From> pPtr)
{
    if (pPtr == nullptr)
        return nullptr;

    using TL = typename From::TL;

    if (TypeConversion<TL>::CanConvert(pPtr->m_iTypeID, IndexOf<TL, std::remove_pointer_t<To>>::value))
        return std::static_pointer_cast<To>(pPtr);

    return nullptr;
}

template<typename To, typename From>
bool CanCast(From* pPtr)
{
    if (pPtr == nullptr)
        return false;

    using TL = typename From::TL;

    return TypeConversion<TL>::CanConvert(pPtr->m_iTypeID, IndexOf<TL, std::remove_pointer_t<To>>::value);
}

template<typename To, typename From>
bool CanCast(std::shared_ptr<From> pPtr)
{
    if (pPtr == nullptr)
        return false;

    using TL = typename From::TL;

    return TypeConversion<TL>::CanConvert(pPtr->m_iTypeID, IndexOf<TL, std::remove_pointer_t<To>>::value);
}


#pragma endregion

#define DECLARE_TL      using TL = TL; int32 m_iTypeID;

#define INIT_TL(Type)   m_iTypeID = IndexOf<TL, Type>::value;