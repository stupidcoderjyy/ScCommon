add_test_target(test_reflect_count_fields
    SOURCES field_count_test.cpp
    LIBS sc::reflect
)

add_test_target(test_reflect_field_index_access
    SOURCES field_index_access_test.cpp
    LIBS sc::reflect
)

add_test_target(test_reflect_field_name_access
    SOURCES field_name_access_test.cpp
    LIBS sc::reflect
)

add_test_target(test_reflect_field_alias
    SOURCES field_alias_test.cpp
    LIBS sc::reflect
)

add_test_target(test_reflect_field_access
    SOURCES field_access_test.cpp
    LIBS sc::reflect
)

add_test_target(test_reflect_enum_access
    SOURCES enum_access_test.cpp
    LIBS sc::reflect
)

add_test_target(test_reflect_all
    SOURCES
    field_access_test.cpp
    field_index_access_test.cpp
    field_name_access_test.cpp
    field_alias_test.cpp
    field_count_test.cpp
    enum_access_test.cpp
    LIBS sc::reflect
)