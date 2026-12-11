cmake_minimum_required(VERSION 3.21)

project(MorseConverter LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(MORSE_CONVERTER_SOURCES
    flutter_interface.cpp
    Source/CodeBook/CodeBook.cpp
    Source/CodeBook/CodeBookLoader.cpp
    Source/CodeBook/HangulParserCodeBook/HangulParserCodeBook.cpp
    Source/CodeBook/MorseCodeBook/HangulMorseCodeBook/HangulMorseCodeBook.cpp
    Source/CodeBook/MorseCodeBook/LatinAlphbetMorseCodeBook/LatinAlphbetMorseCodeBook.cpp
    Source/CodeBook/MorseCodeBook/MorseCodeBook.cpp
    Source/CodeConverter/CodeConverter.cpp
    Source/HangulMorseConverter/HangulMorseConverter.cpp
    Source/HangulParser/HangulParser.cpp
    Source/jsoncpp/jsoncpp.cpp
    Source/LatinAlphabetMorseConverter/LatinAlphabetMorseConverter.cpp
    Source/MorseConverter/MorseConverter.cpp
)

add_library(morseconverter ${MORSE_CONVERTER_SOURCES})

target_include_directories(morseconverter
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}"
)

set_target_properties(morseconverter PROPERTIES
    POSITION_INDEPENDENT_CODE ON
)
