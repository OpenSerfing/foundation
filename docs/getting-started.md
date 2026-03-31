# Getting Started

## Requirements

| Tool | Minimum version |
|------|----------------|
| C++ compiler | GCC 11 / Clang 13 / MSVC 2022 |
| CMake | 3.20 |

No external runtime dependencies.

## Building

```sh
git clone https://github.com/openserfing/foundation.git
cd foundation
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

### Build options

| Option | Default | Description |
|--------|---------|-------------|
| `FOUNDATION_BUILD_TESTS` | `ON` | Build the test suite |
| `FOUNDATION_BUILD_EXAMPLES` | `ON` | Build the example programs |
| `FOUNDATION_BUILD_DOCS` | `OFF` | Generate Doxygen API docs |

```sh
cmake -B build -DFOUNDATION_BUILD_TESTS=OFF -DFOUNDATION_BUILD_EXAMPLES=OFF
```

## Running the tests

```sh
ctest --test-dir build --output-on-failure
```

## Using as a subdirectory

Add Foundation to your project with `add_subdirectory`:

```cmake
add_subdirectory(foundation)
target_link_libraries(your_target PRIVATE Foundation::Foundation)
```

## Your first program

```cpp
#include <foundation/foundation.hpp>
#include <iostream>

int main() {
    const std::string html = R"(
        <!DOCTYPE html>
        <html>
          <head><title>Hello</title></head>
          <body>
            <h1 id="heading">Hello, Foundation!</h1>
            <p class="intro">Prices from &euro;9.99.</p>
          </body>
        </html>
    )";

    auto result = foundation::parse(html);
    if (result.is_err()) {
        std::cerr << "error: " << result.error().message << "\n";
        return 1;
    }

    auto& doc = result.value();

    // Document-level helpers
    std::cout << doc.title() << "\n";           // Hello

    // Find by id
    auto h1 = doc.get_element_by_id("heading");
    if (h1) std::cout << h1->text_content() << "\n";   // Hello, Foundation!

    // Entity decoding is automatic
    auto intro = doc.get_elements_by_tag_name("p");
    if (!intro.empty())
        std::cout << intro[0]->text_content() << "\n"; // Prices from €9.99.

    // Serialize back
    std::cout << doc.to_html() << "\n";
    return 0;
}
```
