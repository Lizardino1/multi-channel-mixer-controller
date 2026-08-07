#include "web_api.hpp"

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "controller_link.hpp"
#include "esp_http_server.h"
#include "esp_check.h"
#include "esp_log.h"
#include "esp_spiffs.h"
#include "mixer_protocol/protocol.h"

namespace {
constexpr char kTag[] = "web_api";
constexpr char kWebRoot[] = "/www";
constexpr std::size_t kFileBufferSize = 1024u;

struct HandlerContext {
    ControllerLink* controller;
};

HandlerContext g_context{};

void set_common_headers(httpd_req_t* req)
{
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
}

esp_err_t send_json(httpd_req_t* req, const char* status, const char* json)
{
    httpd_resp_set_status(req, status);
    httpd_resp_set_type(req, "application/json");
    set_common_headers(req);
    return httpd_resp_sendstr(req, json);
}

esp_err_t send_link_error(httpd_req_t* req, esp_err_t error)
{
    char body[160]{};
    std::snprintf(body,
                  sizeof(body),
                  "{\"ok\":false,\"error\":\"controller_unreachable\",\"detail\":\"%s\"}",
                  esp_err_to_name(error));
    return send_json(req, "503 Service Unavailable", body);
}

bool parse_u32(const char* text, std::uint32_t& value)
{
    char* end = nullptr;
    unsigned long parsed;

    if ((text == nullptr) || (*text == '\0')) {
        return false;
    }

    errno = 0;
    parsed = std::strtoul(text, &end, 10);
    if ((errno != 0) || (end == text) || (*end != '\0') || (parsed > UINT32_MAX)) {
        return false;
    }
    value = static_cast<std::uint32_t>(parsed);
    return true;
}

bool get_query_value(httpd_req_t* req,
                     const char* key,
                     char* value,
                     std::size_t value_size)
{
    char query[256]{};
    if (httpd_req_get_url_query_len(req) >= sizeof(query)) {
        return false;
    }
    if (httpd_req_get_url_query_str(req, query, sizeof(query)) != ESP_OK) {
        return false;
    }
    return httpd_query_key_value(query, key, value, value_size) == ESP_OK;
}

bool parse_recipe(httpd_req_t* req, mixer_recipe_t& recipe)
{
    char value[24]{};
    std::uint32_t parsed = 0u;

    if (!get_query_value(req, "id", value, sizeof(value)) || !parse_u32(value, recipe.recipe_id)) {
        return false;
    }
    if (!get_query_value(req, "duration_ms", value, sizeof(value)) ||
        !parse_u32(value, recipe.duration_ms)) {
        return false;
    }

    recipe.channel_count = MIXER_PROTOCOL_MAX_CHANNELS;
    for (std::size_t i = 0u; i < MIXER_PROTOCOL_MAX_CHANNELS; ++i) {
        char key[8]{};
        std::snprintf(key, sizeof(key), "ch%u", static_cast<unsigned>(i + 1u));
        if (!get_query_value(req, key, value, sizeof(value)) || !parse_u32(value, parsed) ||
            (parsed > 1000u)) {
            return false;
        }
        recipe.channel_permille[i] = static_cast<std::uint16_t>(parsed);
    }
    return true;
}

const char* state_name(std::uint8_t state)
{
    switch (state) {
        case MIXER_STATE_IDLE: return "IDLE";
        case MIXER_STATE_READY: return "READY";
        case MIXER_STATE_RUNNING: return "RUNNING";
        case MIXER_STATE_PAUSED: return "PAUSED";
        case MIXER_STATE_COMPLETE: return "COMPLETE";
        case MIXER_STATE_FAULT: return "FAULT";
        default: return "UNKNOWN";
    }
}

esp_err_t health_handler(httpd_req_t* req)
{
    auto* context = static_cast<HandlerContext*>(req->user_ctx);
    const esp_err_t ping = context->controller->ping();
    char body[160]{};
    std::snprintf(body,
                  sizeof(body),
                  "{\"ok\":true,\"gateway\":\"online\",\"controller\":\"%s\"}",
                  ping == ESP_OK ? "online" : "offline");
    return send_json(req, "200 OK", body);
}

esp_err_t status_handler(httpd_req_t* req)
{
    auto* context = static_cast<HandlerContext*>(req->user_ctx);
    mixer_status_t status{};
    const esp_err_t result = context->controller->get_status(status);
    if (result != ESP_OK) {
        return send_link_error(req, result);
    }

    char body[512]{};
    std::snprintf(body,
                  sizeof(body),
                  "{\"ok\":true,\"state\":\"%s\",\"state_id\":%u,\"fault\":%u,"
                  "\"recipe_id\":%lu,\"elapsed_ms\":%lu,\"channels_permille\":[%u,%u,%u,%u,%u,%u]}",
                  state_name(status.state),
                  static_cast<unsigned>(status.state),
                  static_cast<unsigned>(status.fault_code),
                  static_cast<unsigned long>(status.active_recipe_id),
                  static_cast<unsigned long>(status.elapsed_ms),
                  status.channel_permille[0],
                  status.channel_permille[1],
                  status.channel_permille[2],
                  status.channel_permille[3],
                  status.channel_permille[4],
                  status.channel_permille[5]);
    return send_json(req, "200 OK", body);
}

esp_err_t recipe_handler(httpd_req_t* req)
{
    auto* context = static_cast<HandlerContext*>(req->user_ctx);
    mixer_recipe_t recipe{};
    mixer_result_code_t command_result = MIXER_RESULT_INTERNAL_ERROR;

    if (!parse_recipe(req, recipe)) {
        return send_json(req, "400 Bad Request", "{\"ok\":false,\"error\":\"invalid_recipe\"}");
    }

    const esp_err_t result = context->controller->load_recipe(recipe, command_result);
    if (result != ESP_OK) {
        return send_link_error(req, result);
    }

    char body[96]{};
    std::snprintf(body,
                  sizeof(body),
                  "{\"ok\":%s,\"result\":%u}",
                  command_result == MIXER_RESULT_OK ? "true" : "false",
                  static_cast<unsigned>(command_result));
    return send_json(req,
                     command_result == MIXER_RESULT_OK ? "200 OK" : "409 Conflict",
                     body);
}

using CommandMethod = esp_err_t (ControllerLink::*)(mixer_result_code_t&) noexcept;

esp_err_t simple_command(httpd_req_t* req, CommandMethod method)
{
    auto* context = static_cast<HandlerContext*>(req->user_ctx);
    mixer_result_code_t command_result = MIXER_RESULT_INTERNAL_ERROR;
    const esp_err_t result = (context->controller->*method)(command_result);
    if (result != ESP_OK) {
        return send_link_error(req, result);
    }

    char body[96]{};
    std::snprintf(body,
                  sizeof(body),
                  "{\"ok\":%s,\"result\":%u}",
                  command_result == MIXER_RESULT_OK ? "true" : "false",
                  static_cast<unsigned>(command_result));
    return send_json(req,
                     command_result == MIXER_RESULT_OK ? "200 OK" : "409 Conflict",
                     body);
}

esp_err_t start_handler(httpd_req_t* req)
{
    auto* context = static_cast<HandlerContext*>(req->user_ctx);
    char value[24]{};
    std::uint32_t recipe_id = 0u;
    mixer_result_code_t command_result = MIXER_RESULT_INTERNAL_ERROR;

    if (!get_query_value(req, "id", value, sizeof(value)) || !parse_u32(value, recipe_id)) {
        return send_json(req, "400 Bad Request", "{\"ok\":false,\"error\":\"invalid_recipe_id\"}");
    }

    const esp_err_t result = context->controller->start_batch(recipe_id, command_result);
    if (result != ESP_OK) {
        return send_link_error(req, result);
    }

    char body[96]{};
    std::snprintf(body,
                  sizeof(body),
                  "{\"ok\":%s,\"result\":%u}",
                  command_result == MIXER_RESULT_OK ? "true" : "false",
                  static_cast<unsigned>(command_result));
    return send_json(req,
                     command_result == MIXER_RESULT_OK ? "200 OK" : "409 Conflict",
                     body);
}

esp_err_t pause_handler(httpd_req_t* req)
{
    return simple_command(req, &ControllerLink::pause_batch);
}

esp_err_t resume_handler(httpd_req_t* req)
{
    return simple_command(req, &ControllerLink::resume_batch);
}

esp_err_t abort_handler(httpd_req_t* req)
{
    return simple_command(req, &ControllerLink::abort_batch);
}

const char* content_type_for(const char* path)
{
    const char* extension = std::strrchr(path, '.');
    if (extension == nullptr) return "text/plain";
    if (std::strcmp(extension, ".html") == 0) return "text/html";
    if (std::strcmp(extension, ".js") == 0) return "application/javascript";
    if (std::strcmp(extension, ".css") == 0) return "text/css";
    if (std::strcmp(extension, ".png") == 0) return "image/png";
    if (std::strcmp(extension, ".ico") == 0) return "image/x-icon";
    return "application/octet-stream";
}

esp_err_t static_handler(httpd_req_t* req)
{
    char path[192]{};
    const char* requested = req->uri;
    if ((requested == nullptr) || (std::strcmp(requested, "/") == 0)) {
        requested = "/index.html";
    }

    if ((std::strstr(requested, "..") != nullptr) ||
        (std::snprintf(path, sizeof(path), "%s%s", kWebRoot, requested) >= static_cast<int>(sizeof(path)))) {
        return httpd_resp_send_404(req);
    }

    FILE* file = std::fopen(path, "rb");
    if (file == nullptr) {
        // Vue SPA fallback: unknown client-side route serves index.html.
        file = std::fopen("/www/index.html", "rb");
        if (file == nullptr) {
            return httpd_resp_send_404(req);
        }
        httpd_resp_set_type(req, "text/html");
    } else {
        httpd_resp_set_type(req, content_type_for(path));
    }
    httpd_resp_set_hdr(req, "Cache-Control", "public, max-age=300");

    char buffer[kFileBufferSize]{};
    std::size_t count;
    while ((count = std::fread(buffer, 1u, sizeof(buffer), file)) > 0u) {
        if (httpd_resp_send_chunk(req, buffer, count) != ESP_OK) {
            std::fclose(file);
            httpd_resp_sendstr_chunk(req, nullptr);
            return ESP_FAIL;
        }
    }

    std::fclose(file);
    return httpd_resp_send_chunk(req, nullptr, 0u);
}

esp_err_t register_handler(httpd_handle_t server,
                           const char* uri,
                           httpd_method_t method,
                           esp_err_t (*handler)(httpd_req_t*))
{
    httpd_uri_t descriptor{};
    descriptor.uri = uri;
    descriptor.method = method;
    descriptor.handler = handler;
    descriptor.user_ctx = &g_context;
    return httpd_register_uri_handler(server, &descriptor);
}
}  // namespace

WebApi::WebApi(ControllerLink& controller) noexcept : controller_(controller) {}

esp_err_t WebApi::initialize() noexcept
{
    esp_vfs_spiffs_conf_t fs_config{};
    fs_config.base_path = kWebRoot;
    fs_config.partition_label = "www";
    fs_config.max_files = 8;
    fs_config.format_if_mount_failed = false;
    ESP_RETURN_ON_ERROR(esp_vfs_spiffs_register(&fs_config), kTag, "failed to mount web filesystem");

    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.max_uri_handlers = 16;
    config.uri_match_fn = httpd_uri_match_wildcard;
    config.lru_purge_enable = true;

    httpd_handle_t server = nullptr;
    ESP_RETURN_ON_ERROR(httpd_start(&server, &config), kTag, "failed to start HTTP server");

    g_context.controller = &controller_;
    ESP_RETURN_ON_ERROR(register_handler(server, "/api/health", HTTP_GET, health_handler), kTag, "health handler");
    ESP_RETURN_ON_ERROR(register_handler(server, "/api/status", HTTP_GET, status_handler), kTag, "status handler");
    ESP_RETURN_ON_ERROR(register_handler(server, "/api/recipe", HTTP_POST, recipe_handler), kTag, "recipe handler");
    ESP_RETURN_ON_ERROR(register_handler(server, "/api/batch/start", HTTP_POST, start_handler), kTag, "start handler");
    ESP_RETURN_ON_ERROR(register_handler(server, "/api/batch/pause", HTTP_POST, pause_handler), kTag, "pause handler");
    ESP_RETURN_ON_ERROR(register_handler(server, "/api/batch/resume", HTTP_POST, resume_handler), kTag, "resume handler");
    ESP_RETURN_ON_ERROR(register_handler(server, "/api/batch/abort", HTTP_POST, abort_handler), kTag, "abort handler");
    ESP_RETURN_ON_ERROR(register_handler(server, "/*", HTTP_GET, static_handler), kTag, "static handler");

    server_ = server;
    ESP_LOGI(kTag, "HTTP API and embedded web UI ready");
    return ESP_OK;
}
