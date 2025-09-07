# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Build Commands

This project uses CMake with platform-specific build scripts:

- **Windows x64**: `build_win64.bat` (requires VCPKG_ROOT and ARROW_GIT_REPOSITORY environment variables)
- **Windows x86**: `build_win32.bat` (requires VCPKG_ROOT and ARROW_GIT_REPOSITORY environment variables)
- **Manual CMake**: `cmake .. && cmake --build . --parallel 8 --config Release`

### Recommended Build Command (from warpdrive directory)

```powershell
& "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\Launch-VsDevShell.ps1"
$env:VCPKG_ROOT = "C:/vcpkg"
cd C:\Users\NUC\dev\warpdrive
cmake --build build --target ODBCAbstraction --config Release --clean-first
```

### Prerequisites
- Set `VCPKG_ROOT` to vcpkg installation directory (use forward slashes)
- Optionally set `ARROW_GIT_REPOSITORY` (defaults to https://github.com/apache/arrow)

## Testing

- **Unit tests**: Built automatically as `arrow_odbc_spi_impl_test` executable
- **Run tests**: `ctest` or execute `build/test/Release/bin/arrow_odbc_spi_impl_test` directly
- **Test files**: Located in `flight_sql/accessors/*_test.cc` and `flight_sql/*_test.cc`
- **Performance tests**: Python-based tests in `odbc_perf_testing/` directory

## Architecture

### High-Level Structure

This is a C++ library implementing FlightSQL ODBC driver functionality, designed to work with a separate C wrapper repository for full ODBC compliance.

**Core Components:**

1. **odbcabstraction/**: Generic ODBC abstraction layer
   - `spi/`: Service Provider Interface defining Driver, Connection, Statement, ResultSet abstractions
   - `odbc_impl/`: Concrete ODBC implementations (ODBCConnection, ODBCStatement, etc.)
   - Provides platform-independent ODBC functionality

2. **flight_sql/**: FlightSQL-specific implementation
   - `FlightSqlDriver`: Main driver class implementing odbcabstraction::Driver
   - `FlightSqlConnection`: Connection management with Arrow Flight clients
   - `FlightSqlStatement`: Query execution and metadata operations
   - `FlightSqlResultSet`: Result data handling and cursor management

### Data Access Layer

**Accessors Pattern** (`flight_sql/accessors/`):
- Type-specific array accessors for different Arrow data types
- `primitive_array_accessor`: Numeric types (int, float, etc.)
- `string_array_accessor`: Variable-length string data
- `date/time/timestamp_array_accessor`: Temporal data types
- `decimal_array_accessor`: High-precision decimal numbers
- `boolean_array_accessor`: Boolean values
- `binary_array_accessor`: Binary/blob data

### Key Dependencies

- **Apache Arrow**: Core Arrow Flight and FlightSQL client (built from source)
- **Boost**: Locale, filesystem, and other utilities
- **gRPC**: Communication protocol for Arrow Flight
- **OpenSSL**: TLS/SSL support for secure connections
- **Google Test**: Unit testing framework
- **spdlog**: Structured logging

### Build System Details

- Uses ExternalProject to build Apache Arrow from Git (tag: b050bd0d31db6412256cec3362c0d57c9732e1f2)
- Platform-specific configurations for MSVC, macOS, and Linux
- Static linking preferred for distribution
- Windows includes UI components for DSN configuration

### Connection and Configuration

- Connection string parsing in `config/connection_string_parser.h`
- SSL/TLS configuration via `flight_sql_ssl_config.h`
- Authentication methods support in `flight_sql_auth_method.h`
- Windows DSN UI in `ui/` directory

This library handles the core FlightSQL protocol implementation and data type conversions, while relying on the separate C wrapper for ODBC API entry points.