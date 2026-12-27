add_executable(DebzFuzzCut
    main.cpp
)

# DebsCore carries all includes/libs transitively
target_link_libraries(DebzFuzzCut PRIVATE DebsCore)