# CMake generated Testfile for 
# Source directory: /home/ashman/ensc351/work/project/ensc-351-project-STASH/full_integration_v3/STASH_full_integration
# Build directory: /home/ashman/ensc351/work/project/ensc-351-project-STASH/full_integration_v3/STASH_full_integration/build_v3
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
add_test(timer_logic "/home/ashman/ensc351/work/project/ensc-351-project-STASH/full_integration_v3/STASH_full_integration/build_v3/timer_test")
set_tests_properties(timer_logic PROPERTIES  _BACKTRACE_TRIPLES "/home/ashman/ensc351/work/project/ensc-351-project-STASH/full_integration_v3/STASH_full_integration/CMakeLists.txt;50;add_test;/home/ashman/ensc351/work/project/ensc-351-project-STASH/full_integration_v3/STASH_full_integration/CMakeLists.txt;0;")
add_test(session_cycles "/home/ashman/ensc351/work/project/ensc-351-project-STASH/full_integration_v3/STASH_full_integration/build_v3/session_cycle_test")
set_tests_properties(session_cycles PROPERTIES  _BACKTRACE_TRIPLES "/home/ashman/ensc351/work/project/ensc-351-project-STASH/full_integration_v3/STASH_full_integration/CMakeLists.txt;57;add_test;/home/ashman/ensc351/work/project/ensc-351-project-STASH/full_integration_v3/STASH_full_integration/CMakeLists.txt;0;")
add_test(selected_durations "/home/ashman/ensc351/work/project/ensc-351-project-STASH/full_integration_v3/STASH_full_integration/build_v3/selected_durations_test")
set_tests_properties(selected_durations PROPERTIES  _BACKTRACE_TRIPLES "/home/ashman/ensc351/work/project/ensc-351-project-STASH/full_integration_v3/STASH_full_integration/CMakeLists.txt;64;add_test;/home/ashman/ensc351/work/project/ensc-351-project-STASH/full_integration_v3/STASH_full_integration/CMakeLists.txt;0;")
subdirs("hal")
subdirs("app")
