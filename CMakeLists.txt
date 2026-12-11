cmake_minimum_required(VERSION 3.25)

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

# Install into a Flutter project layout: cmake --install <build-dir> --prefix dist/flutter --strip
if(ANDROID)
    install(TARGETS morseconverter
        LIBRARY DESTINATION "android/app/src/main/jniLibs/${ANDROID_ABI}"
    )
endif()

install(FILES
    Json/MorseEnglishCodeBook.json
    Json/MorseKoreanCodeBook.json
    Json/KoreanConsonantLetterCodeBook.json
    Json/KoreanMiddleVowerLetterCodeBook.json
    Json/KoreanLastConsonantLetterCodeBook.json
    Json/KoreanLastJaeumLetterCodeBook.json
    Json/KoreanMoeumLetterCodeBook.json
    DESTINATION assets/codebooks
)

install(FILES
    flutter_interface.h
    docs/FLUTTER_FFI_ANDROID_GUIDE.md
    DESTINATION native_reference
)

install(FILES
    Flutter/README.md
    DESTINATION .
)

install(FILES
    Flutter/lib/native/morse_converter.dart
    DESTINATION lib/native
)

if(ANDROID)
    add_custom_target(flutter-handoff
        COMMAND "${CMAKE_COMMAND}" -E rm -rf "${CMAKE_SOURCE_DIR}/dist/flutter"
        COMMAND "${CMAKE_COMMAND}" --preset android-x86_64
        COMMAND "${CMAKE_COMMAND}" --build --preset android-x86_64
        COMMAND "${CMAKE_COMMAND}" --install "${CMAKE_BINARY_DIR}" --prefix "${CMAKE_SOURCE_DIR}/dist/flutter" --strip
        COMMAND "${CMAKE_COMMAND}" --install "${CMAKE_SOURCE_DIR}/build/android-x86_64" --prefix "${CMAKE_SOURCE_DIR}/dist/flutter" --strip
        COMMENT "Packaging Android libraries and Flutter integration files into dist/flutter"
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
        VERBATIM
    )
    add_dependencies(flutter-handoff morseconverter)
endif()
