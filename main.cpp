#include <iostream>
#include <csignal>
#include <curl/curl.h>
#include <nlohmann/json.hpp>
#include <dotenv.h>
#include <fmt/color.h>


namespace {

    // Types

    struct CurlDeleter {
        void operator()(CURL* val) const { if (val) curl_easy_cleanup(val); }
    };

    struct CurlSlightDeleter {
        void operator()(curl_slist* val) const { if (val) curl_slist_free_all(val); }
    };

    using CurlWrapper = std::unique_ptr<CURL, CurlDeleter>;

    using CurlSlightWrapper = std::unique_ptr<curl_slist, CurlSlightDeleter>;


    // Constants

    constexpr std::string DEFAULT_MODEL = "gpt-5.2";

    constexpr std::string DEFAULT_BADGE_TEXT;

    constexpr auto DEFAULT_BADGE_BACKGROUND = fmt::color::gray;

    constexpr auto DEFAULT_BADGE_COLOR = fmt::color::white;

    constexpr int DEFAULT_BADGE_WIDTH = 24;

    constexpr int DEFAULT_BADGE_PADDINGS = 1;

    constexpr std::string DEFAULT_ROLE = "user";

    const std::vector<nlohmann::json> DEFAULT_CONTEXT = {
        {
            {"role", "developer"},
            {"content", "You are a helpful assistant."},
        }
    };

    constexpr std::string OPENAI_API_URL = "https://api.openai.com";

    constexpr std::string OPENAI_API_COMPLETIONS_METHOD = "/v1/chat/completions";

    const std::string OPENAI_API_COMPLETIONS_URL = OPENAI_API_URL + OPENAI_API_COMPLETIONS_METHOD;


    // Variables

    volatile std::sig_atomic_t global_do_stop{false};

    volatile std::sig_atomic_t global_last_signal{0};


    // Functions

    CurlWrapper get_curl() {
        return CurlWrapper(curl_easy_init());
    }

    CurlSlightWrapper get_curl_slight(curl_slist* val) {
        return CurlSlightWrapper(val);
    }

    std::string badge(const std::string& val = DEFAULT_BADGE_TEXT, const fmt::color background = DEFAULT_BADGE_BACKGROUND, const fmt::color color = DEFAULT_BADGE_COLOR, const int paddings = DEFAULT_BADGE_PADDINGS, const int width = DEFAULT_BADGE_WIDTH) {

        // Getting the text

        std::string text;

        text += std::string(paddings, ' ');

        text += val;

        text += std::string(paddings, ' ');


        // Getting the badge

        std::string badge;

        badge += std::string(width, ' ');

        badge = badge.replace(0, text.length(), text);


        return fmt::format(fmt::fg(color) | fmt::bg(background), "{}", badge);
    }

    void add_to_context(std::string text, std::string role, std::vector<nlohmann::json> &context) {
        context.push_back({
            {"role", role},
            {"content", text},
        });
    }

    size_t write_curl_response(void* val, const size_t num_chunks, const size_t chunk_size, void* ptr) {
        const size_t total = num_chunks * chunk_size;
        auto* str_ptr = static_cast<std::string*>(ptr);

        str_ptr->append(static_cast<char*>(val), total);

        return total;
    }

    std::string obj_to_response(const nlohmann::json& val) {

        // Getting the choices

        const auto& choices = val["choices"];

        if (choices.empty())
            throw std::runtime_error("Unable to get response: The choices contains no items: " + val.dump(2));


        // Getting the choice

        const nlohmann::json& first = choices[0];

        if (!first.contains("message"))
            throw std::runtime_error("Unable to get response: The choice contain no message: " + val.dump(2));


        // Getting the message

        const auto message = first.value("message", nlohmann::json());

        if (!message.contains("content") || !message["content"].is_string())
            throw std::runtime_error("Unable to get response: The message contain no content: " + val.dump(2));


        // Getting the content

        const auto content = message.value("content", std::string());

        if (content.empty())
            throw std::runtime_error("Unable to get response: The content is empty: " + val.dump(2));


        return content;
    }

    std::string get_response(const std::vector<nlohmann::json> &context = DEFAULT_CONTEXT, const std::string &role = DEFAULT_ROLE, const std::string &model = DEFAULT_MODEL) {

        // Getting the API Key

        const auto openai_api_key = std::getenv("OPENAI_API_KEY");

        if (!openai_api_key)
            throw std::runtime_error("Unable to get response: The API key is not set");


        // Getting the request object

        const nlohmann::json request_data = {
            {"model", model},
            {"messages", context},
        };


        // Getting the CURL

        const auto curl = get_curl();

        if (!curl)
            throw std::runtime_error("Unable to get CURL: The initialization returned nothing");


        // Getting the data

        const std::string auth_header_str = std::string("Authorization: Bearer ") + openai_api_key;


        // Getting the headers

        curl_slist* headersList = nullptr;

        headersList = curl_slist_append(headersList, "Content-Type: application/json");
        headersList = curl_slist_append(headersList, auth_header_str.c_str());

        const auto headers = get_curl_slight(headersList);


        // Setting the CURL opts

        const auto data_str = request_data.dump();

        std::string response_str;

        curl_easy_setopt(curl.get(), CURLOPT_CUSTOMREQUEST, "POST");
        curl_easy_setopt(curl.get(), CURLOPT_URL, OPENAI_API_COMPLETIONS_URL.c_str());
        curl_easy_setopt(curl.get(), CURLOPT_HTTPHEADER, headers.get());
        curl_easy_setopt(curl.get(), CURLOPT_POSTFIELDS, data_str.c_str());
        curl_easy_setopt(curl.get(), CURLOPT_POSTFIELDSIZE, data_str.size());
        curl_easy_setopt(curl.get(), CURLOPT_WRITEFUNCTION, write_curl_response);
        curl_easy_setopt(curl.get(), CURLOPT_WRITEDATA, &response_str);


        // Making a request

        const auto code = curl_easy_perform(curl.get());

        if (code != CURLE_OK)
            throw std::runtime_error(std::string("Unable to get response: ") + curl_easy_strerror(code));


        // Getting the HTTP code

        long http_code = 0;

        curl_easy_getinfo(curl.get(), CURLINFO_RESPONSE_CODE, &http_code);


        // Doing some checks

        if (http_code != 200)
            throw std::runtime_error("Unable to get response: The CURL did not complete well: " + response_str + " (" + std::to_string(http_code) + ")");


        // Parsing the response

        const auto response_obj = nlohmann::json::parse(response_str);

        if (!response_obj.contains("choices") || !response_obj["choices"].is_array())
            throw std::runtime_error("Unable to get response: The data contains no 'choices': " + response_str);


        return obj_to_response(response_obj);
    }

    void on_signal(const int sig) noexcept {
        global_last_signal = sig;
        global_do_stop = true;
    }

    void use_signals() {
        struct sigaction sa{};

        std::memset(&sa, 0, sizeof(sa));
        sa.sa_handler = &on_signal;

        sigemptyset(&sa.sa_mask);
        // sa.sa_flags = SA_RESTART;


        // Doing some checks

        if (sigaction(SIGINT,  &sa, nullptr) != 0)
            throw std::runtime_error("Sigaction 'SIGINT' failed");

        if (sigaction(SIGTERM, &sa, nullptr) != 0)
            throw std::runtime_error("Sigaction 'SIGTERM' failed");

        if (sigaction(SIGHUP,  &sa, nullptr) != 0)
            throw std::runtime_error("Sigaction 'SIGHUP' failed");
    }
}


int main() {

    // Third-parties

    use_signals();

    dotenv::init();


    // Getting the ENV

    const auto openai_api_model = std::getenv("OPENAI_API_MODEL");


    // Getting the CURL

    const auto curl_global = curl_global_init(CURL_GLOBAL_DEFAULT);

    if (curl_global != CURLE_OK) {
        std::cerr << "Unable to get CURL: " << curl_easy_strerror(curl_global) << std::endl;
        return 1;
    }


    // Starting the loop

    std::vector<nlohmann::json> context = DEFAULT_CONTEXT;

    try {
        while (true) {

            // Doing some checks

            if (global_do_stop) {
                curl_global_cleanup();
                return 0;
            }


            // Getting the input

            std::string prompt;

            std::cout << std::endl << badge("You") << std::endl << "> ";

            std::getline(std::cin, prompt);

            std::cout << std::endl;


            // Updating the data

            add_to_context(prompt, "user", context);


            // Making a request

            try {
                const auto response = get_response(context, DEFAULT_ROLE, openai_api_model ? openai_api_model : DEFAULT_MODEL);

                add_to_context(response, "assistant", context);

                std::cout << std::endl << badge("GPT", fmt::color::deep_sky_blue) << std::endl << response << std::endl << std::endl;
            } catch (std::exception &e) {
                add_to_context(std::string("An internal error has occurred, the response has been suspended"), "developer", context);

                std::cout << std::endl << badge("Error", fmt::color::deep_pink) << std::endl << e.what() << std::endl << std::endl;
            }
        }
    } catch (std::exception &e) {
        std::cerr << e.what() << std::endl;

        curl_global_cleanup();

        return 1;
    }
}
