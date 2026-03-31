# Foundation

![License](https://img.shields.io/badge/license-GPL--3.0-green)
![C++](https://img.shields.io/badge/C%2B%2B-20-orange)

**Foundation** is a cross-platform C++ library for HTML parsing and DOM manipulation.
It is part of the **OpenSerfing** ecosystem.

## Build

Requires **CMake 3.20+** and a C++20-capable compiler (GCC 11+, Clang 13+, MSVC 2022+).

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

To run the tests:

```sh
cmake --build build
ctest --test-dir build --output-on-failure
```

To build without tests or examples:

```sh
cmake -B build -DFOUNDATION_BUILD_TESTS=OFF -DFOUNDATION_BUILD_EXAMPLES=OFF
cmake --build build
```

## Quick Example

```cpp
#include <foundation/foundation.hpp>
#include <iostream>

int main() {
    const std::string html = R"(
        <html><body>
            <h1 id="title">Hello</h1>
            <p>World</p>
        </body></html>
    )";

    auto result = foundation::parse(html);
    if (result.is_err()) {
        std::cerr << "Parse error: " << result.error().message << "\n";
        return 1;
    }

    auto& doc = result.value();

    auto title = doc.get_element_by_id("title");
    if (title) {
        std::cout << title->text_content() << "\n"; // Hello
    }

    auto paragraphs = doc.get_elements_by_tag_name("p");
    for (const auto& p : paragraphs) {
        std::cout << p->text_content() << "\n"; // World
    }

    std::cout << doc.to_html() << "\n";
    return 0;
}
```

## Linking with CMake

```cmake
add_subdirectory(foundation)
target_link_libraries(your_target PRIVATE Foundation::Foundation)
```

## License

Foundation is licensed under the **GNU General Public License v3.0 or later**.
See [LICENSE](LICENSE) for the full text.

## Author

AnmiTaliDev \<anmitalidev@nuros.org\>
