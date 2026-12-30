<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="https://raw.githubusercontent.com/nio-cpp/logo/main/svg/nio-logo-dark-transparent.svg">
    <img alt="nio" src="https://raw.githubusercontent.com/nio-cpp/logo/main/svg/nio-logo-light-transparent.svg" height="88">
  </picture>
</p>

<h3 align="center">nio-formats</h3>

<p align="center">Serialization of C++ structs, without macros and registration</p>

<p align="center">
  <img alt="C++20" src="https://img.shields.io/badge/C%2B%2B-20-A3A3A3">
  <img alt="Linux, macOS, Windows" src="https://img.shields.io/badge/Linux%20%7C%20macOS%20%7C%20Windows-22C55E">
  <img alt="MIT or Apache 2.0" src="https://img.shields.io/badge/license-MIT%20%7C%20Apache--2.0-FBBF24">
</p>

<!-- shared:usage -->

## Usage

```cpp
#include <nio/core/log.hpp>
#include <nio/formats/json.hpp>

namespace json = nio::formats::json;

struct server_t
{
    std::string host;
    int port;
    std::vector<std::string> tags;
    std::optional<int> timeout;
};

int main()
{
    // JSON -> struct
    server_t server = R"({"host":"example.com","port":443,"tags":["edge"]})" | json::from_json_str<server_t>;

    // struct -> JSON: {"host":"example.com","port":443,"tags":["edge"],"timeout":30}
    server.timeout = 30;
    NIO_LOG_INFO("{}", server | json::to_json_str);

    // untrusted input does not have to throw: all the errors at once, each with its path
    std::vector<json::parse_error_info> errors;
    if (!json::from_json_str<server_t>(R"({"host":1,"port":"x"})", errors)) {
        for (const json::parse_error_info& error : errors)
            NIO_LOG_WARN("{}", error); // host and port have wrong types, tags is missing
    }
}
```

<!-- /shared -->

## Get it

Requirements:

- CMake 3.24+
- [CPM.cmake](https://github.com/cpm-cmake/CPM.cmake) 0.40+

```cmake
CPMAddPackage("gh:nio-cpp/formats#main")
target_link_libraries(app PRIVATE nio::formats)
```

Dependencies, downloaded at configure time:

| Dependency | Used for |
|---|---|
| [nio-cpp/core](https://github.com/nio-cpp/core) | base utilities, with its dependencies |
| [pfr_non_boost](https://github.com/apolukhin/pfr_non_boost) | reflection of aggregates |
| [Boost](https://www.boost.org) | Boost.JSON |

To list a dependency explicitly, put it before the libraries which depend on it.

If you prefer to manage the dependencies yourself, set `NIO_FETCH_DEPENDENCIES=OFF`: nothing is downloaded,
and the library looks for them with `find_package()`.
See the [own-dependencies](https://github.com/nio-cpp/examples/tree/main/own-dependencies) example.

More examples are in [nio-cpp/examples](https://github.com/nio-cpp/examples).

<!-- shared:components -->

## Components

| Component | Target | Headers | Namespace | Built on |
|---|---|---|---|---|
| `json` | `nio::formats::json` | `nio/formats/json/` | `nio::formats::json` | `nio-core`, Boost.JSON, pfr |

- **Reflection for aggregates**: fields are read and written by their names
- **Depth limit**: documents deeper than 32 are rejected, `parse_options_t::max_depth` changes it
- **Custom types**: specialize the reader and writer (`reader.hpp`, `writer.hpp`)

<!-- /shared -->

<!-- shared:options -->

## Options

| Option | Own build | As a dependency | What it controls |
|---|---|---|---|
| `NIO_ENABLE_TESTING` | ON | OFF | tests |
| `NIO_ENABLE_INSTALL` | ON | OFF | install rules |
| `NIO_DEPS_TAG` | `main` | `main` | git tag of the nio dependencies <!-- public --> |

<!-- /shared -->

## Development

```sh
cmake --preset debug-linux      # debug-macos, debug-windows
cmake --build build
ctest --test-dir build
```

<!-- shared:formatting -->

## Formatting

The code is formatted with `clang-format` of the major version pinned in `cmake/clang-format-version.cmake`.

```sh
cmake -S . -B build
cmake --build build --target format-check       # prints what differs
cmake --build build --target format             # reformats
cmake -DMODE=check -P cmake/format-run.cmake    # without configuring the project; -DMODE=format reformats
```

`clang-format-<version>` (or `clang-format` of that major version) is taken from `PATH`. Another path: `-DNIO_CLANG_FORMAT=<path>`, any version: `-DNIO_FORMAT_USE_SYSTEM=ON`.

<!-- /shared -->

### Installing clang-format

Static binaries of the pinned version for Linux, macOS and Windows: [clang-format-static](https://github.com/nio-cpp/clang-format-static/blob/main/docs/install.md).
