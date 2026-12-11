/**
 * Copyright (C) 2026 ZIMO Elektronik
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published
 * by the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program. If not, see <https://gnu.org>.
 *
 *
 *
 *
 *
 * LibULF C interface
 *
 * \file    src/libulf/libulf.cpp
 * \author  Jonas Gahlert
 * \date    04.05.2026
 */

#include "ulf/c/libulf.h"
#include <cassert>
#include <functional>
#include <thread>
#include "bridge/bridge.hpp"
#include "bridge/bridge_zpp.hpp"
#include "bridge/bridge_zsu.hpp"
#include "log/logger.hpp"
#include "ulf/cpp/ulf_error.hpp"

bridge::Bridge* to_bridge(libulf_handle handle) {
  return reinterpret_cast<bridge::Bridge*>(handle);
}

zpp::File* to_zpp(zpp_handle handle) {
  return reinterpret_cast<zpp::File*>(handle);
}

zsu::File* to_zsu(zsu_handle handle) {
  return reinterpret_cast<zsu::File*>(handle);
}

thread_local char const* last_what = nullptr;

static void (*log_callback)(log_level, char const*) = nullptr;

/// Template helper to cover `bool` and `int` results
template<typename F, typename O>
requires std::same_as<O, bool> || std::same_as<O, int>
libulf_error execute_impl(F&& operation, O* out) {
  auto const res{std::invoke(operation)};
  *out = static_cast<O>(res);
  return LIBULF_OK;
}

/// Template helper to cover `string` result
template<typename F>
libulf_error execute_impl(F&& operation, char* d_out, size_t* l_out) {
  std::string const res{std::invoke(operation)};
  std::copy_n(res.begin(), std::min(*l_out, res.size()), d_out);
  *l_out = std::min(*l_out, res.size());
  return LIBULF_OK;
}

/// Template helper to dry code
template<typename F, typename... Args>
libulf_error execute(F&& operation, Args&&... args) {
  try {
    return execute_impl(std::forward<F>(operation),
                        std::forward<Args>(args)...);
  } catch (libulf::ulf_error const& e) {
    last_what = e.what();
    return static_cast<libulf_error>(static_cast<libulf::Error>(e));
  } catch (...) {
    last_what = "BUG! Sonething bad has happened and no one knows what!";
    return LIBULF_ERR_UNKNOWN;
  }
}

/** ---------------------------------------------------
 *  Bridge
 *  ---------------------------------------------------
 */

libulf_handle libulf_create(void) {
  return reinterpret_cast<libulf_instance*>(new bridge::Bridge());
}

void libulf_destroy(libulf_handle handle) { delete to_bridge(handle); }

libulf_error libulf_init(libulf_handle handle) {
  try {
    to_bridge(handle)->init();
    return LIBULF_OK;
  } catch (libulf::ulf_error const& e) {
    last_what = e.what();
    return static_cast<libulf_error>(static_cast<libulf::Error>(e));
  } catch (...) {
    last_what = "BUG! Sonething bad has happened and no one knows what!";
    return LIBULF_ERR_UNKNOWN;
  }
}

libulf_error libulf_open(libulf_handle handle, uint16_t vid, uint16_t pid) {
  try {
    to_bridge(handle)->open(vid, pid);
    return LIBULF_OK;
  } catch (libulf::ulf_error const& e) {
    last_what = e.what();
    return static_cast<libulf_error>(static_cast<libulf::Error>(e));
  } catch (...) {
    last_what = "BUG! Sonething bad has happened and no one knows what!";
    return LIBULF_ERR_UNKNOWN;
  }
}

libulf_error libulf_openFd(libulf_handle handle, int Fd) {
  try {
    to_bridge(handle)->openFd(Fd);
    return LIBULF_OK;
  } catch (libulf::ulf_error const& e) {
    last_what = e.what();
    return static_cast<libulf_error>(static_cast<libulf::Error>(e));
  } catch (...) {
    last_what = "BUG! Sonething bad has happened and no one knows what!";
    return LIBULF_ERR_UNKNOWN;
  }
}

libulf_error libulf_close(libulf_handle handle) {
  try {
    to_bridge(handle)->close();
    return LIBULF_OK;
  } catch (libulf::ulf_error const& e) {
    last_what = e.what();
    return static_cast<libulf_error>(static_cast<libulf::Error>(e));
  } catch (...) {
    last_what = "BUG! Sonething bad has happened and no one knows what!";
    return LIBULF_ERR_UNKNOWN;
  }
}

libulf_error libulf_set_rts(libulf_handle handle, bool enable) {
  try {
    to_bridge(handle)->setRTS(enable);
    return LIBULF_OK;
  } catch (libulf::ulf_error const& e) {
    last_what = e.what();
    return static_cast<libulf_error>(static_cast<libulf::Error>(e));
  } catch (...) {
    last_what = "BUG! Sonething bad has happened and no one knows what!";
    return LIBULF_ERR_UNKNOWN;
  }
}

libulf_error libulf_set_dtr(libulf_handle handle, bool enable) {
  try {
    to_bridge(handle)->setDTR(enable);
    return LIBULF_OK;
  } catch (libulf::ulf_error const& e) {
    last_what = e.what();
    return static_cast<libulf_error>(static_cast<libulf::Error>(e));
  } catch (...) {
    last_what = "BUG! Sonething bad has happened and no one knows what!";
    return LIBULF_ERR_UNKNOWN;
  }
}

char const* libulf_last_error_string() { return last_what; }

void libulf_set_log_callback(void (*callback)(log_level, char const*)) {
  log_callback = callback;
  if (log_callback)
    internal::log::Logger::get().setFunctor(
      [](internal::log::Level level, std::string_view msg) {
        log_callback(static_cast<log_level>(level), msg.data());
      });
  else internal::log::Logger::get().setFunctor(nullptr);
}

void libulf_set_log_level(log_level level) {
  internal::log::Logger::get().setLevel(
    static_cast<internal::log::Level>(level));
}

/** ---------------------------------------------------
 *  Bridge COM
 *  ---------------------------------------------------
 */

libulf_error libulf_com_ping(libulf_handle hlib, char* buf, size_t* len) {
  return execute([&]() { return to_bridge(hlib)->com().ping(); }, buf, len);
}

libulf_error libulf_com_reset(libulf_handle hlib, bool* success) {
  return execute([&]() { return to_bridge(hlib)->com().reset(); }, success);
}

libulf_error libulf_com_susiv2(libulf_handle hlib, bool* success) {
  return execute([&]() { return to_bridge(hlib)->com().susiv2(); }, success);
}

libulf_error libulf_com_mdu_ein(libulf_handle hlib, bool* success) {
  return execute([&]() { return to_bridge(hlib)->com().mdu_ein(); }, success);
}

libulf_error libulf_com_decup_ein(libulf_handle hlib, bool* success) {
  return execute([&]() { return to_bridge(hlib)->com().decup_ein(); }, success);
}

/** ---------------------------------------------------
 *  Bridge SUSIV2
 *  ---------------------------------------------------
 */

libulf_error
libulf_susiv2_cv_read(libulf_handle hlib, uint16_t cv, int* value) {
  return execute([&]() { return to_bridge(hlib)->susiv2().cvRead(cv); }, value);
}

libulf_error libulf_susiv2_cv_write(libulf_handle hlib,
                                    uint16_t cv,
                                    uint8_t value,
                                    bool* success) {
  return execute([&]() { return to_bridge(hlib)->susiv2().cvWrite(cv, value); },
                 success);
}

libulf_error libulf_susiv2_zpp_erase(libulf_handle hlib, bool* success) {
  return execute([&]() { return to_bridge(hlib)->susiv2().zppErase(); },
                 success);
}

libulf_error libulf_susiv2_zpp_write(libulf_handle hlib,
                                     zpp_handle hzpp,
                                     uint32_t index,
                                     bool* success) {
  return execute(
    [&]() { return to_bridge(hlib)->susiv2().zppWrite(to_zpp(hzpp), index); },
    success);
}

libulf_error libulf_susiv2_features(libulf_handle hlib, bool* success) {
  return execute([&]() { return to_bridge(hlib)->susiv2().features(); },
                 success);
}

libulf_error libulf_susiv2_exit(libulf_handle hlib,
                                bool reboot,
                                bool cv8_reset,
                                bool* success) {
  return execute(
    [&]() {
      return to_bridge(hlib)->susiv2().exit(reboot == 0 ? false : true,
                                            cv8_reset == 0 ? false : true);
    },
    success);
}

libulf_error libulf_susiv2_zpp_lc_dc_query(libulf_handle hlib,
                                           zpp_handle hzpp,
                                           bool* success) {
  return execute(
    [&]() { return to_bridge(hlib)->susiv2().zppLcDcQuery(to_zpp(hzpp)); },
    success);
}

/** ---------------------------------------------------
 *  Bridge MDU_EIN
 *  ---------------------------------------------------
 */

libulf_error libulf_mdu_ein_enter_mdu(libulf_handle hlib, bool* success) {
  return execute([&]() { return to_bridge(hlib)->mdu_ein().enterMDU(); },
                 success);
}

libulf_error libulf_mdu_ein_enter_dcc_zsu(
  libulf_handle hlib, uint32_t id, uint32_t sn, bool done, bool* success) {
  return execute(
    [&]() { return to_bridge(hlib)->mdu_ein().enterDCCZSU(id, sn, done > 0); },
    success);
}

libulf_error libulf_mdu_ein_enter_dcc_zpp(libulf_handle hlib,
                                          uint32_t sn,
                                          bool done,
                                          bool* success) {
  return execute(
    [&]() { return to_bridge(hlib)->mdu_ein().enterDCCZPP(sn, done > 0); },
    success);
}

libulf_error libulf_mdu_ein_ping(libulf_handle hlib,
                                 uint32_t sn,
                                 uint32_t id,
                                 bool* success) {
  return execute([&]() { return to_bridge(hlib)->mdu_ein().ping(sn, id); },
                 success);
}

libulf_error libulf_mdu_ein_ping_all(libulf_handle hlib, bool* success) {
  return execute([&]() { return to_bridge(hlib)->mdu_ein().ping(); }, success);
}

libulf_error libulf_mdu_ein_config_transfer_rate(libulf_handle hlib,
                                                 uint8_t transfer_rate,
                                                 bool* success) {
  assert(transfer_rate >= 0u && transfer_rate <= 4u);
  return execute(
    [&]() {
      return to_bridge(hlib)->mdu_ein().configTransferRate(
        static_cast<mdu::TransferRate>(transfer_rate));
    },
    success);
}

libulf_error
libulf_mdu_ein_cv_read(libulf_handle hlib, uint16_t cv, int* value) {
  return execute([&]() { return to_bridge(hlib)->mdu_ein().cvRead(cv); },
                 value);
}

libulf_error libulf_mdu_ein_cv_write(libulf_handle hlib,
                                     uint16_t cv,
                                     uint8_t value,
                                     bool* success) {
  return execute(
    [&]() { return to_bridge(hlib)->mdu_ein().cvWrite(cv, value); }, success);
}

libulf_error libulf_mdu_ein_busy(libulf_handle hlib, bool* success) {
  return execute([&]() { return to_bridge(hlib)->mdu_ein().busy(); }, success);
}

libulf_error libulf_mdu_ein_zpp_valid_query(libulf_handle hlib,
                                            zpp_handle hzpp,
                                            bool* success) {
  return execute(
    [&]() { return to_bridge(hlib)->mdu_ein().zppValidQuery(to_zpp(hzpp)); },
    success);
}

libulf_error libulf_mdu_ein_zpp_lc_dc_query(libulf_handle hlib,
                                            zpp_handle hzpp,
                                            bool* success) {
  return execute(
    [&]() { return to_bridge(hlib)->mdu_ein().zppLcDcQuery(to_zpp(hzpp)); },
    success);
}

libulf_error
libulf_mdu_ein_zpp_erase(libulf_handle hlib, zpp_handle hzpp, bool* success) {
  return execute(
    [&]() { return to_bridge(hlib)->mdu_ein().zppErase(to_zpp(hzpp)); },
    success);
}

libulf_error libulf_mdu_ein_zpp_update(libulf_handle hlib,
                                       zpp_handle hzpp,
                                       uint32_t index,
                                       bool* success) {
  return execute(
    [&]() { return to_bridge(hlib)->mdu_ein().zppUpdate(to_zpp(hzpp), index); },
    success);
}

libulf_error libulf_mdu_ein_zpp_update_end(libulf_handle hlib,
                                           zpp_handle hzpp,
                                           bool* success) {
  return execute(
    [&]() { return to_bridge(hlib)->mdu_ein().zppUpdateEnd(to_zpp(hzpp)); },
    success);
}

libulf_error libulf_mdu_ein_zpp_exit_reset(libulf_handle hlib, bool* success) {
  return execute([&]() { return to_bridge(hlib)->mdu_ein().zppExitReset(); },
                 success);
}

libulf_error libulf_mdu_ein_zsu_salsa20_iv(libulf_handle hlib,
                                           zsu_handle hzsu,
                                           size_t firmware_index,
                                           bool* success) {
  return execute(
    [&]() {
      return to_bridge(hlib)->mdu_ein().zsuSalsa20IV(
        to_zsu(hzsu)->firmwares.at(firmware_index));
    },
    success);
}

libulf_error libulf_mdu_ein_zsu_erase(libulf_handle hlib,
                                      zsu_handle hzsu,
                                      size_t firmware_index,
                                      bool* success) {
  return execute(
    [&]() {
      return to_bridge(hlib)->mdu_ein().zsuErase(
        to_zsu(hzsu)->firmwares.at(firmware_index));
    },
    success);
}

libulf_error libulf_mdu_ein_zsu_update(libulf_handle hlib,
                                       zsu_handle hzsu,
                                       size_t firmware_index,
                                       uint32_t index,
                                       bool* success) {
  return execute(
    [&]() {
      return to_bridge(hlib)->mdu_ein().zsuUpdate(
        to_zsu(hzsu)->firmwares.at(firmware_index), index);
    },
    success);
}

libulf_error libulf_mdu_ein_zsu_crc32_start(libulf_handle hlib,
                                            zsu_handle hzsu,
                                            size_t firmware_index,
                                            bool* success) {
  return execute(
    [&]() {
      return to_bridge(hlib)->mdu_ein().zsuCRC32Start(
        to_zsu(hzsu)->firmwares.at(firmware_index));
    },
    success);
}

libulf_error libulf_mdu_ein_zsu_crc32_result(libulf_handle hlib,
                                             bool* success) {
  return execute([&]() { return to_bridge(hlib)->mdu_ein().zsuCRC32Result(); },
                 success);
}

libulf_error libulf_mdu_ein_zsu_crc32_result_exit(libulf_handle hlib,
                                                  bool* success) {
  return execute(
    [&]() { return to_bridge(hlib)->mdu_ein().zsuCRC32ResultExit(); }, success);
}

/** ---------------------------------------------------
 *  Bridge DECUP_EIN
 *  ---------------------------------------------------
 */

libulf_error libulf_decup_ein_enter_zsu(libulf_handle hlib, bool* success) {
  return execute([&]() { return to_bridge(hlib)->decup_ein().enterZSU(); },
                 success);
}

libulf_error libulf_decup_ein_enter_zpp(libulf_handle hlib, bool* success) {
  return execute([&]() { return to_bridge(hlib)->decup_ein().enterZPP(); },
                 success);
}

libulf_error
libulf_decup_ein_zsu_decoder_id(libulf_handle hlib, uint8_t id, bool* success) {
  return execute(
    [&]() { return to_bridge(hlib)->decup_ein().zsuDecoderId(id); }, success);
}

libulf_error libulf_decup_ein_zsu_page_count(libulf_handle hlib,
                                             zsu_handle hzsu,
                                             size_t firmware_index,
                                             bool* success) {
  return execute(
    [&]() {
      return to_bridge(hlib)->decup_ein().zsuPageCount(
        to_zsu(hzsu)->firmwares.at(firmware_index));
    },
    success);
}

libulf_error libulf_decup_ein_zsu_security_bytes(libulf_handle hlib,
                                                 bool* success) {
  return execute(
    [&]() { return to_bridge(hlib)->decup_ein().zsuSecurityBytes(); }, success);
}

libulf_error libulf_decup_ein_zsu_blocks(libulf_handle hlib,
                                         zsu_handle hzsu,
                                         size_t firmware_index,
                                         uint32_t index,
                                         bool* success) {
  return execute(
    [&]() {
      return to_bridge(hlib)->decup_ein().zsuBlocks(
        to_zsu(hzsu)->firmwares.at(firmware_index), index);
    },
    success);
}

libulf_error
libulf_decup_ein_cv_read(libulf_handle hlib, uint16_t cv, int* value) {
  return execute([&]() { return to_bridge(hlib)->decup_ein().cvRead(cv); },
                 value);
}

libulf_error libulf_decup_ein_cv_write(libulf_handle hlib,
                                       uint16_t cv,
                                       uint8_t value,
                                       bool* success) {
  return execute(
    [&]() { return to_bridge(hlib)->decup_ein().cvWrite(cv, value); }, success);
}

libulf_error libulf_decup_ein_zpp_decoder_id(libulf_handle hlib, int* id) {
  return execute([&]() { return to_bridge(hlib)->decup_ein().decoderId(); },
                 id);
}

libulf_error libulf_decup_ein_zpp_erase_flash(libulf_handle hlib,
                                              bool* success) {
  return execute([&]() { return to_bridge(hlib)->decup_ein().zppFlashErase(); },
                 success);
}

libulf_error libulf_decup_ein_zpp_write_flash(libulf_handle hlib,
                                              zpp_handle hzpp,
                                              size_t index,
                                              bool* success) {
  return execute(
    [&]() {
      return to_bridge(hlib)->decup_ein().zppWrite(to_zpp(hzpp), index);
    },
    success);
}

/** ---------------------------------------------------
 *  Bridge ZPP
 *  ---------------------------------------------------
 */

zpp_handle libulf_zpp_read(char const* c, size_t length) {
  std::string_view s(c, length);
  return reinterpret_cast<zpp_handle>(
    bridge::ZPP::read(std::filesystem::path{s}));
}

void libulf_zpp_release(zpp_handle zpp) {
  return bridge::ZPP::release(reinterpret_cast<zpp::File*>(zpp));
}

unsigned int libulf_zpp_block_count(zpp_handle zpp) {
  return bridge::ZPP::blocks(reinterpret_cast<zpp::File*>(zpp));
}

unsigned int libulf_zpp_cv_count(zpp_handle const hzpp) {
  return to_zpp(hzpp)->cvs.size();
}

uint16_t libulf_zpp_cv_address(zpp_handle const hzpp, unsigned int index) {
  return to_zpp(hzpp)->cvs.at(index).first;
}

uint8_t libulf_zpp_cv_value(zpp_handle const hzpp, unsigned int index) {
  return to_zpp(hzpp)->cvs.at(index).second;
}

char const* libulf_zpp_author(zpp_handle zpp) {
  return bridge::ZPP::author(reinterpret_cast<zpp::File*>(zpp)).data();
}

char const* libulf_zpp_email(zpp_handle zpp) {
  return bridge::ZPP::email(reinterpret_cast<zpp::File*>(zpp)).data();
}

/** ---------------------------------------------------
 *  Bridge ZSU
 *  ---------------------------------------------------
 */

zsu_handle libulf_zsu_read(char const* c, size_t length) {
  std::string_view s{c, length};
  return reinterpret_cast<zsu_handle>(
    bridge::ZSU::read(std::filesystem::path{s}));
}

void libulf_zsu_release(zsu_handle zsu) {
  assert(zsu);
  return bridge::ZSU::release(reinterpret_cast<zsu::File*>(zsu));
}

uint32_t libulf_zsu_get_firmware_count(zsu_handle const zsu) {
  assert(zsu);
  return reinterpret_cast<zsu::File*>(zsu)->firmwares.size();
}

uint32_t libulf_zsu_get_firmware_id(zsu_handle const zsu,
                                    size_t const firmware_index) {
  assert(zsu);
  return reinterpret_cast<zsu::File*>(zsu)->firmwares.at(firmware_index).id;
}

char const* libulf_zsu_get_firmware_name(zsu_handle const zsu,
                                         size_t const firmware_index) {
  assert(zsu);
  return reinterpret_cast<zsu::File*>(zsu)
    ->firmwares.at(firmware_index)
    .name.data();
}

char const* libulf_zsu_get_firmware_major_version(zsu_handle const zsu,
                                                  size_t const firmware_index) {
  assert(zsu);
  return reinterpret_cast<zsu::File*>(zsu)
    ->firmwares.at(firmware_index)
    .major_version.data();
}

char const* libulf_zsu_get_firmware_minor_version(zsu_handle const zsu,
                                                  size_t const firmware_index) {
  assert(zsu);
  return reinterpret_cast<zsu::File*>(zsu)
    ->firmwares.at(firmware_index)
    .minor_version.data();
}

int libulf_zsu_get_firmware_type(zsu_handle const zsu,
                                 size_t const firmware_index) {
  assert(zsu);
  return reinterpret_cast<zsu::File*>(zsu)->firmwares.at(firmware_index).type;
}

uint32_t libulf_zsu_get_firmware_block_count(zsu_handle const zsu,
                                             size_t const firmware_index) {
  assert(zsu);
  return bridge::ZSU::blockCount(
    reinterpret_cast<zsu::File*>(zsu)->firmwares.at(firmware_index));
}
uint8_t const* libulf_zsu_get_firmware_data(zsu_handle const zsu,
                                            size_t const firmware_index) {
  assert(zsu);
  return reinterpret_cast<zsu::File*>(zsu)
    ->firmwares.at(firmware_index)
    .bin.data();
}

size_t libulf_zsu_get_firmware_data_size(zsu_handle const zsu,
                                         size_t const firmware_index) {
  assert(zsu);
  return reinterpret_cast<zsu::File*>(zsu)
    ->firmwares.at(firmware_index)
    .bin.size();
}
