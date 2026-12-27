add_executable(DebsFuzzCut
    main.cpp
)

# DebsCore carries all includes/libs transitively
target_link_libraries(DebsFuzzCut PRIVATE DebsCore)