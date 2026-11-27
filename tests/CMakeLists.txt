# Each test is a separate Qt Test executable registered with CTest.
# Run: ctest --test-dir <build-dir> --output-on-failure
function(add_gui_test name)
    qt_add_executable(${name} ${name}.cpp)
    target_link_libraries(${name} PRIVATE
            Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Test
            gui_logic
            thermal_conductivity_evaluators)
    add_test(NAME ${name} COMMAND ${name})
    # Widgets render without a display
    # A broken stop() would otherwise hang the thread join for minutes
    set_tests_properties(${name} PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
            TIMEOUT 60)
endfunction()

add_gui_test(tst_colormap)
add_gui_test(tst_heatfieldview)
add_gui_test(tst_simulationrunner)
add_gui_test(tst_sequential_stop)
