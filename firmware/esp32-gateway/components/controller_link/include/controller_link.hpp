#pragma once

#include <cstdint>

#include "esp_err.h"
#include "mixer_protocol/protocol.h"

class ControllerLink final {
public:
    esp_err_t initialize() noexcept;
    esp_err_t ping() noexcept;
    esp_err_t get_status(mixer_status_t& status) noexcept;
    esp_err_t load_recipe(const mixer_recipe_t& recipe, mixer_result_code_t& result) noexcept;
    esp_err_t start_batch(std::uint32_t recipe_id, mixer_result_code_t& result) noexcept;
    esp_err_t pause_batch(mixer_result_code_t& result) noexcept;
    esp_err_t resume_batch(mixer_result_code_t& result) noexcept;
    esp_err_t abort_batch(mixer_result_code_t& result) noexcept;

private:
    esp_err_t transact(std::uint8_t request_type,
                       const std::uint8_t* payload,
                       std::uint16_t payload_length,
                       mixer_frame_t& response,
                       std::uint32_t timeout_ms) noexcept;

    esp_err_t command(std::uint8_t request_type,
                      const std::uint8_t* payload,
                      std::uint16_t payload_length,
                      mixer_result_code_t& result) noexcept;

    void* mutex_{nullptr};
    std::uint16_t next_sequence_{1u};
    bool initialized_{false};
};
