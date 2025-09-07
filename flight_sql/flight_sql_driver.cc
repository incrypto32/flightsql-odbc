/*
 * Copyright (C) 2020-2022 Dremio Corporation
 *
 * See "LICENSE" for license information.
 */

#include "flight_sql_connection.h"
#include "odbcabstraction/utils.h"
#include <odbcabstraction/spd_logger.h>
#include <odbcabstraction/platform.h>
#include <odbcabstraction/logger.h>
#include <flight_sql/flight_sql_driver.h>


#define DEFAULT_MAXIMUM_FILE_SIZE 16777216
#define CONFIG_FILE_NAME "arrow-odbc.ini"

namespace driver {
namespace flight_sql {

using odbcabstraction::Connection;
using odbcabstraction::OdbcVersion;
using odbcabstraction::LogLevel;
using odbcabstraction::SPDLogger;

namespace {
  LogLevel ToLogLevel(int64_t level) {
    switch (level) {
      case 0:
        return LogLevel::LogLevel_TRACE;
      case 1:
        return LogLevel::LogLevel_DEBUG;
      case 2:
        return LogLevel::LogLevel_INFO;
      case 3:
        return LogLevel::LogLevel_WARN;
      case 4:
        return LogLevel::LogLevel_ERROR;
      default:
        return LogLevel::LogLevel_OFF;
    }
  }
}

FlightSqlDriver::FlightSqlDriver()
    : diagnostics_("Apache Arrow", "Flight SQL", OdbcVersion::V_3),
      version_("0.9.0.0")
{
  LOG_TRACE("ENTRY: FlightSqlDriver::FlightSqlDriver()");
  RegisterLog();
  LOG_TRACE("EXIT: FlightSqlDriver::FlightSqlDriver()");
}

std::shared_ptr<Connection>
FlightSqlDriver::CreateConnection(OdbcVersion odbc_version) {
  LOG_TRACE("ENTRY: FlightSqlDriver::CreateConnection(odbc_version={})", static_cast<int>(odbc_version));
  auto connection = std::make_shared<FlightSqlConnection>(odbc_version, version_);
  LOG_TRACE("EXIT: FlightSqlDriver::CreateConnection() -> connection created");
  return connection;
}

odbcabstraction::Diagnostics &FlightSqlDriver::GetDiagnostics() {
  LOG_TRACE("ENTRY: FlightSqlDriver::GetDiagnostics()");
  LOG_TRACE("EXIT: FlightSqlDriver::GetDiagnostics() -> diagnostics reference");
  return diagnostics_;
}

void FlightSqlDriver::SetVersion(std::string version) {
  LOG_TRACE("ENTRY: FlightSqlDriver::SetVersion(version='{}')", version);
  version_ = std::move(version);
  LOG_TRACE("EXIT: FlightSqlDriver::SetVersion()");
}

void FlightSqlDriver::RegisterLog() {
  // Note: Cannot use LOG_TRACE here as logger is not yet initialized
  odbcabstraction::PropertyMap propertyMap;
  driver::odbcabstraction::ReadConfigFile(propertyMap, CONFIG_FILE_NAME);

  auto log_enable_iterator = propertyMap.find(SPDLogger::LOG_ENABLED);
  auto log_enabled = log_enable_iterator != propertyMap.end() ?
    odbcabstraction::AsBool(log_enable_iterator->second) : false;
  if (!log_enabled) {
    return;
  }

  auto log_path_iterator = propertyMap.find(SPDLogger::LOG_PATH);
  auto log_path =
    log_path_iterator != propertyMap.end() ? log_path_iterator->second : "";
  if (log_path.empty()) {
    return;
  }

  auto log_level_iterator = propertyMap.find(SPDLogger::LOG_LEVEL);
  auto log_level =
          ToLogLevel(log_level_iterator != propertyMap.end() ? std::stoi(log_level_iterator->second) : 1);
  if (log_level == odbcabstraction::LogLevel_OFF) {
    return;
  }

  auto maximum_file_size_iterator = propertyMap.find(SPDLogger::MAXIMUM_FILE_SIZE);
  auto maximum_file_size = maximum_file_size_iterator != propertyMap.end() ?
    std::stoi(maximum_file_size_iterator->second) : DEFAULT_MAXIMUM_FILE_SIZE;

  auto maximum_file_quantity_iterator = propertyMap.find(SPDLogger::FILE_QUANTITY);
  auto maximum_file_quantity =
    maximum_file_quantity_iterator != propertyMap.end() ? std::stoi(
      maximum_file_quantity_iterator->second) : 1;

  std::unique_ptr<odbcabstraction::SPDLogger> logger(new odbcabstraction::SPDLogger());

  logger->init(maximum_file_quantity, maximum_file_size,
                                    log_path, log_level);
  odbcabstraction::Logger::SetInstance(std::move(logger));
  
  // Test that logging is working immediately after setup
  using odbcabstraction::Logger;
  if (Logger::GetInstance()) {
    Logger::GetInstance()->log(odbcabstraction::LogLevel_INFO, []() {
      return "FlightSQL ODBC logging system initialized successfully";
    });
    // Now that logger is initialized, we can use LOG_TRACE
    LOG_TRACE("FlightSqlDriver::RegisterLog() completed successfully");
  }
}

} // namespace flight_sql
} // namespace driver
