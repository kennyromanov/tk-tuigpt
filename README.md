# TUI GPT (Pet Project)

**TUI GPT** is a C++ terminal chat client for the OpenAI Chat Completions API. It keeps a running conversation context, prints colored role badges, and loads environment variables from a local `.env` file.

## Installation

1. Install **dependencies** with vcpkg (`libcurl` optional):

```shell
/path/to/vcpkg install libcurl nlohmann_json fmt
```

2. Configure and **build** with CMake + Ninja:

```shell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_TOOLCHAIN_FILE=/path/to/vcpkg.cmake -DCMAKE_MAKE_PROGRAM=/path/to/ninja -DBUILD_DOCS=OFF
cmake --build build
```

## Usage

1. Create a `.env` **file** in the build directory:

```shell
cp .env.example build/.env
```

> ```env
> OPENAI_API_MODEL=gpt-5.2
> OPENAI_API_KEY=
> ```
> 💡 `OPENAI_API_MODEL` is optional and defaults to `gpt-5.2`.

2. Run the **app**:

```shell
./build/tuigpt
```

💡 Type a prompt and press Enter. Use Ctrl+C to exit.

## Troubleshooting

- _"Unable to get response: The API key is not set"_:  
  ✅ **Ensure** `build/.env` exists and contains a valid key.
- CMake can't find packages:  
  ✅ **Verify** the vcpkg toolchain path and re-run configure.
- `libcurl` errors at link time:  
  ✅ **Install** `libcurl` via vcpkg or disable curl usage in your build setup.

---

**TUI GPT (Pet Project)**  
by Kenny Romanov
