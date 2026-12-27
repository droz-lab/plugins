# Moteurs des generateurs du live (Droz Orbiter et suivants), C++ pur, sans JUCE, en en-tetes seulement :
# Euclide, percussions synthe, acid (corpus de lignes facon 303 en degres), ear candy (sons rares dans les trous).
# Rien n'est tire au hasard sans graine : meme demande, meme sortie, sur toutes les machines.
add_library(droz_gen INTERFACE)
add_library(droz::gen ALIAS droz_gen)
target_include_directories(droz_gen INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_features(droz_gen INTERFACE cxx_std_20)

add_executable(droz_gen_tests tests/tests.cpp)
target_link_libraries(droz_gen_tests PRIVATE droz::gen)
add_test(NAME droz_gen_tests COMMAND droz_gen_tests)
