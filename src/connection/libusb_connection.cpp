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
 * LibusbConnection
 *
 * \file    src/connection/libusb_connection.cpp
 * \author  Jonas Gahlert
 * \date    21.04.2026
 */

#include "libusb_connection.hpp"
#include <cassert>
#include <cstdint>
#include <format>
#include <utility>
#include <vector>
#include <ztl/ztl.hpp>
#include "log/logger.hpp"
#include "ulf/cpp/ulf_error.hpp"

/// USB Request type
enum class bmRequestType : uint8_t {
  CDC = 0x21uz,
};

/// USB Request field
enum class bRequest : uint8_t {
  SET_CONTROL_LINE_STATE = 0x22uz,
};

namespace internal {

/**
 * Initialize the Libusb context
 *
 * \throws ulf_error   First error occurred
 */
void LibusbConnection::init() {
#ifdef ANDROID
  // We can't search devices on Android
  libusb_set_option(NULL, LIBUSB_OPTION_WEAK_AUTHORITY);
  libusb_set_option(nullptr, LIBUSB_OPTION_NO_DEVICE_DISCOVERY);
#endif
  if (auto const rc{libusb_init(nullptr)})
    throw libulf::ulf_error(libulf::map(rc),
                            "Unable to initialize libusb connection");
}

/**
 * Open connection
 *
 * \warning DO NOT CALL THIS ON ANDROID
 *
 * \param vid VID
 * \param pid PID
 *
 * \throws ulf_error   First error occurred
 */
void LibusbConnection::open(uint16_t vid, uint16_t pid) {
  if (_handle) {
    throw libulf::ulf_error{
      libulf::Error::usb,
      "Attempted to open a new device, but a device exists already"};
    std::unreachable();
  }

  LOG_INFO("Opening device [{:04X}:{:04X}]", vid, pid);

  _handle = libusb_open_device_with_vid_pid(nullptr, vid, pid);
  if (!_handle) {
    throw libulf::ulf_error{libulf::Error::usb, "Unable to open device."};
    std::unreachable();
  }

  LOG_TRACE("Opened device {:04x}:{:04x}", vid, pid);

  config();
  claim();
}

/**
 * Open connection from file descriptor
 *
 * \note This exists mainly for Android, as the devices need to be opened from
 * Java / Kotlin side
 *
 * \throws ulf_error   First error occurred
 */
void LibusbConnection::openFd(int Fd) {
  if (_handle) {
    throw libulf::ulf_error{
      libulf::Error::usb,
      "Attempted to open a new device, but a device exists already"};
    std::unreachable();
  }

  LOG_INFO("Opening device with File descriptor {}", fd);

  if (auto rc{libusb_wrap_sys_device(nullptr, (intptr_t)Fd, &_handle)};
      rc != LIBUSB_SUCCESS) {
    throw libulf::ulf_error{libulf::map(rc), "Unable to open device."};
    std::unreachable();
  }

  LOG_TRACE("Wrapped sys device");

  config();
  claim();
}

/**
 * Config connection
 *
 * \note Configures internals
 *
 * \throws ulf_error   First error occurred
 */
void LibusbConnection::config() {
  LOG_DEBUG("Configuring open device");

  if (!_handle) {
    throw libulf::ulf_error{
      libulf::Error::usb,
      "Attempted to configure connection without an open device!"};
    std::unreachable();
  }

  LOG_TRACE("Retrieving device configuration");
  // Populate endpoints
  libusb_config_descriptor* config{};
  auto rc{
    libusb_get_active_config_descriptor(libusb_get_device(_handle), &config)};
  if (rc != LIBUSB_SUCCESS) {
    throw libulf::ulf_error{libulf::map(rc),
                            "Unable to retrieve config descriptor."};
    std::unreachable();
  }

  std::vector<uint8_t> tx_eps, rx_eps;

  LOG_TRACE("Found {} interfaces", static_cast<int>(config->bNumInterfaces));
  for (int i = 0; i < config->bNumInterfaces; i++) {
    const struct libusb_interface_descriptor* inter_desc =
      &config->interface[i].altsetting[0];

    LOG_TRACE("Found {} endpoints on interface {}",
              inter_desc->bNumEndpoints,
              inter_desc->bInterfaceNumber);

    for (int k = 0; k < inter_desc->bNumEndpoints; k++) {
      const struct libusb_endpoint_descriptor* ep = &inter_desc->endpoint[k];

      LOG_TRACE(
        "Endpoint {} is of type {}", ep->bEndpointAddress, ep->bmAttributes);

      if ((ep->bmAttributes & 0x03) == LIBUSB_TRANSFER_TYPE_BULK) {
        if ((ep->bEndpointAddress & 0x80) == LIBUSB_ENDPOINT_OUT) {
          tx_eps.push_back(ep->bEndpointAddress);
          _interface = inter_desc->bInterfaceNumber;
        } else {
          rx_eps.push_back(ep->bEndpointAddress);
        }
      }
    }
  }
  libusb_free_config_descriptor(config);

  if (tx_eps.size() != 1) {
    throw libulf::ulf_error{libulf::Error::usb,
                            "Unexpected number of TX endpoints"};
    std::unreachable();
  }
  if (rx_eps.size() != 1) {
    throw libulf::ulf_error{libulf::Error::usb,
                            "Unexpected number of RC endpoints"};
    std::unreachable();
  }

  _tx_ep = tx_eps.front();
  _rx_ep = rx_eps.front();

  LOG_TRACE("Configured interface: {}", _interface);
  LOG_TRACE("Configured endpoints: transmit [{}] receive [{}]", _tx_ep, _rx_ep);
}

/**
 * Claim Interface
 *
 * \throws ulf_error   First error occurred
 */
void LibusbConnection::claim() {
  LOG_DEBUG("Claiming interface {} on open device", _interface);

  using std::operator""sv;
  if (!_handle) {
    throw libulf::ulf_error{
      libulf::Error::usb,
      "Attempted to claim an interface without an open device!"};
    std::unreachable();
  }

  auto rc{libusb_kernel_driver_active(_handle, _interface)};
  if (rc == 1) {
    LOG_TRACE("Kernel driver attached, attempting to detach");

    rc = libusb_detach_kernel_driver(_handle, _interface);
    if (rc != LIBUSB_SUCCESS) {
      throw libulf::ulf_error{libulf::map(rc),
                              "Unable to detach kernel driver."};
      std::unreachable();
    }
    LOG_TRACE("Detached kernel driver from interface {}", _interface);
  } else {
    LOG_TRACE("libusb returned {} on driver check", rc);
  }

  rc = libusb_claim_interface(_handle, _interface);
  if (rc != LIBUSB_SUCCESS) {
    throw libulf::ulf_error{libulf::map(rc),
                            "Unable to claim interface {} on open device."};
    std::unreachable();
  }

  LOG_TRACE("Successfully claimed interface {} on open device", _interface);
}

/**
 * Release Interface
 *
 * \throws ulf_error   First error occurred
 */
void LibusbConnection::release() {
  LOG_DEBUG("Releasing interface {} on open device", _interface);

  using std::operator""sv;
  if (!_handle) {
    throw libulf::ulf_error{
      libulf::Error::usb,
      "Attempted to release an interface without an open device!"};
    std::unreachable();
  }

  auto rc{libusb_release_interface(_handle, _interface)};

  if (rc != LIBUSB_SUCCESS) {
    throw libulf::ulf_error{libulf::map(rc), "Unable to release interface."};
    std::unreachable();
  }

  LOG_TRACE("Re-attaching kernel driver");

  rc = libusb_attach_kernel_driver(_handle, _interface);
  if (rc != LIBUSB_SUCCESS)
    LOG_ERROR("Unable to re-attach kernel driver. Code: {}", rc);
}

/**
 * Close device
 *
 * \warning On Android, the device should be opened and closed from Java /
 * Kotlin
 */
void LibusbConnection::close() {
  LOG_INFO("Closing interface {} on open device", _interface);

  release();

  if (!_handle) {
    LOG_WARN("Attemted to close a device without an open device!");
    return;
  }

  libusb_close(_handle);
  _handle = nullptr;
  return;
}

/**
 * Flush RX Buffer
 *
 * \todo Refactor, as waiting for an exception is probably not the most
 * elegant thing here
 */
void LibusbConnection::flush() {
  LOG_DEBUG("Flushing Buffers");
  ztl::inplace_vector<uint8_t, 64u> buffer;
  try {
    while (true) read_all(buffer, 1);

  } catch (libulf::ulf_error e) {}
}

/**
 * Sets the RTS line state
 *
 * \param enable Enable if true, otherwise disable
 */
void LibusbConnection::setRTS(bool enable) {
  LOG_DEBUG("Set RTS line to {}", enable);

  uint8_t s{_ps.dtr << 1u | enable << 0u};
  if (auto const rc{libusb_control_transfer(
        _handle,
        std::to_underlying(bmRequestType::CDC),
        std::to_underlying(bRequest::SET_CONTROL_LINE_STATE),
        s,
        _interface,
        nullptr,
        0u,
        0u)};
      rc != LIBUSB_SUCCESS) {
    throw libulf::ulf_error{libulf::map(rc), "Failed to set RTS line state"};
    std::unreachable();
  }

  _ps.rts = enable;
}

/**
 * Sets the DTR line state
 *
 * \param enable Enable if true, otherwise disable
 */
void LibusbConnection::setDTR(bool enable) {
  LOG_DEBUG("Set DTR line to {}", enable);

  uint8_t s{enable << 1u | _ps.rts << 0u};
  if (auto const rc{libusb_control_transfer(
        _handle, 0x21u, 0x22u, s, _interface, nullptr, 0u, 0u)};
      rc != LIBUSB_SUCCESS) {
    throw libulf::ulf_error{libulf::map(rc), "Failed to set DTR line state"};
    std::unreachable();
  }

  _ps.dtr = enable;
}

/**
 * Write payload
 *
 * \param payload Payload
 * \param timeout Timeout
 *
\throws ulf_error   On timeout or other error
 */
void LibusbConnection::_write(std::span<uint8_t const> payload,
                              uint32_t timeout) {
  LOG_TRACE("Transmitting {:02x}", payload);
  if (auto rc{
        libusb_bulk_transfer(_handle,
                             _tx_ep,
                             std::bit_cast<unsigned char*>(payload.data()),
                             payload.size(),
                             nullptr,
                             timeout)};
      rc != LIBUSB_SUCCESS)
    throw libulf::ulf_error{libulf::map(rc), "Transmit Error"};
}

/**
 * Receive to buffer
 *
 * \param buffer      Buffer
 * \param length      Buffer length
 * \param received    Actual received
 * \param terminator  Terminator
 * \param timeout     Timeout
 *
\throws ulf_error   On timeout or other error
 */
void LibusbConnection::_read_until(uint8_t* buffer,
                                   uint32_t length,
                                   int* received,
                                   uint8_t terminator,
                                   uint32_t timeout) {
  using std::operator""sv;

  LOG_DEBUG("Receiving until terminator {:02x}, wait time {}",
            static_cast<int>(terminator),
            timeout);

  if (auto rc{libusb_bulk_transfer(
        _handle, _rx_ep, buffer, length, received, timeout)};
      rc != LIBUSB_SUCCESS)
    throw libulf::ulf_error{libulf::map(rc), "Receive Error"};

  LOG_TRACE(
    "Received {} byte, payload {:02x}",
    *received,
    std::span<uint8_t const>(buffer, static_cast<unsigned int>(*received)));

} // namespace internal

/**
 * Receive to buffer
 *
 * \param buffer    Buffer
 * \param length    Buffer length
 * \param received  Actual received
 * \param timeout   Timeout
 *
\throws ulf_error   On timeout or other error
 */
void LibusbConnection::_read_all(uint8_t* buffer,
                                 uint32_t length,
                                 int* received,
                                 uint32_t timeout) {
  using std::operator""sv;

  LOG_DEBUG("Receiving data, wait time {}", static_cast<int>(timeout));

  if (auto rc{libusb_bulk_transfer(
        _handle, _rx_ep, buffer, length, received, timeout)};
      rc != LIBUSB_SUCCESS)
    throw libulf::ulf_error{libulf::map(rc), "Receive Error"};

  LOG_TRACE(
    "Received {} byte, payload {:02x}",
    *received,
    std::span<uint8_t const>(buffer, static_cast<unsigned int>(*received)));
}

} // namespace internal
