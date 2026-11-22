#pragma once
#include "Types.h"
#include "Allocator.h"
#include <array>
#include <vector>
#include <list>
#include <queue>
#include <stack>
#include <map>
#include <set>
#include <unordered_map>
#include <unordered_set>

template<typename Type, uint32 Size>
using Array = std::array<Type, Size>;

template<typename Type>
using Vector = std::vector<Type, STLAllocator<Type>>;

template<typename Type>
using List = std::list<Type, STLAllocator<Type>>;

template<typename key, typename Type, typename Pred = std::less<key>>
using Map = std::map<key, Type, Pred, STLAllocator<std::pair<const key, Type>>>;

template<typename key, typename Pred = std::less<key>>
using Set = std::set<key, Pred, STLAllocator<key>>;

template<typename Type>
using Deque = std::deque<Type, STLAllocator<Type>>;

template<typename Type, typename Container = Deque<Type>>
using Queue = std::queue<Type, Container>;

template<typename Type, typename Container = Deque<Type>>
using Stack = std::stack<Type, Container>;

template <class Type, class Container = std::vector<Type>, class Pred = std::less<typename Container::value_type>>
using Priority_queue = std::priority_queue<Type, Container, Pred>;

using String = std::basic_string<char, std::char_traits<char>, STLAllocator<char>>;
using WString = std::basic_string<wchar_t, std::char_traits<wchar_t>, STLAllocator<wchar_t>>;

template<typename Key, typename Type, typename Hasher = std::hash<Key>, typename KeyEq = std::equal_to<Key>>
using UnorderedMap = std::unordered_map<Key, Type, Hasher, KeyEq, STLAllocator<std::pair<const Key, Type>>>;

template<typename Key, typename Hasher = std::hash<Key>, typename KeyEq = std::equal_to<Key>>
using UnorderedSet = std::unordered_set<Key, Hasher, KeyEq, STLAllocator<Key>>;