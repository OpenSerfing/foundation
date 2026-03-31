# Contributing to Foundation

Thank you for your interest in contributing to Foundation. All contributions are welcome
and reviewed by the main author before merging.

## Getting Started

1. Fork the repository on GitHub.
2. Create a feature branch from `main`:
   ```sh
   git checkout -b feat/my-feature
   ```
3. Make your changes, following the coding standards described below.
4. Run the tests and confirm they pass:
   ```sh
   cmake -B build && cmake --build build && ctest --test-dir build
   ```
5. Open a pull request against the `main` branch. Describe what you changed and why.

## Code Style

- **Language standard:** C++20 minimum. Use C++23 features only where widely supported.
- **Naming:** `PascalCase` for types, `snake_case` for functions and variables,
  `UPPER_SNAKE_CASE` for macros, `m_` prefix for private members.
- **Headers:** `#pragma once`, self-contained, minimal includes.
- **Ownership:** No raw owning pointers. Use `std::shared_ptr` / `std::unique_ptr`.
- **Error handling:** No exceptions in the parsing core. Use `Result<T, E>`.
- **Documentation:** Every public API must have a Doxygen-style comment (`/// @brief ...`).
- **Formatting:** Consistent with the existing code. 4-space indentation.
- **No decorative comment separators** (lines of dashes, boxes of asterisks, etc.).

## Commit Message Convention

This project follows [Conventional Commits](https://www.conventionalcommits.org/):

```
<type>(<optional scope>): <short description>

<optional body>
```

Allowed types:

| Type       | When to use                                          |
|------------|------------------------------------------------------|
| `feat`     | A new feature                                        |
| `fix`      | A bug fix                                            |
| `docs`     | Documentation changes only                           |
| `test`     | Adding or updating tests                             |
| `refactor` | Code restructuring without behaviour change          |
| `perf`     | Performance improvements                             |
| `build`    | Build system or dependency changes                   |
| `ci`       | CI configuration changes                             |
| `chore`    | Maintenance tasks that don't fit the above           |

Examples:

```
feat(parser): support self-closing tags in foreign content
fix(node): return nullptr from get_element_by_id when tree is empty
docs(readme): add CMake linking instructions
```

## Reporting Issues

Open an issue on GitHub and include:

- A minimal, self-contained HTML input that reproduces the problem.
- The output you observed.
- The output you expected.
- Your compiler version, OS, and CMake version.

## Review

All pull requests are reviewed by the main author (AnmiTaliDev). Please be patient
and be prepared to iterate based on feedback. There is no automated merge — every
change is examined before it lands in `main`.
