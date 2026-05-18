#include <iostream>
#include <fstream>
#include <string>
#include <memory>
#include <thread>
#include <chrono>
#include <algorithm>
#include <random>
#include <curl/curl.h>
#include <nlohmann/json.hpp>
#include <hueplusplus/Bridge.h>
#include <hueplusplus/Light.h>
#include <hueplusplus/LinHttpHandler.h>

using json = nlohmann::json;
using namespace hueplusplus;

// --- JSON-konfiguraation lukeminen ---
struct Config {
    std::string bridge_ip;
    std::string username;
    std::string location;
    int light_id;
    std::string owm_api_key;
};

Config loadConfig(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open())
        throw std::runtime_error("Failed to open config file");

    json j;
    file >> j;
    return Config{j["bridge_ip"], j["username"], j["location"], j["light_id"], j["owm_api_key"]};
}

// --- CURL HTTP GET ---
/* size_t WriteCallback(void* contents, size_t size, size_t nmemb, void* userp) {
    ((std::string*)userp)->append((char*)contents, size * nmemb);
    return size * nmemb;
}
*/

/* std::string httpGet(const std::string& url) {
    CURL* curl = curl_easy_init();
    std::string readBuffer;
    if(curl) {
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &readBuffer);
        CURLcode res = curl_easy_perform(curl);
        if(res != CURLE_OK)
            std::cerr << "curl error: " << curl_easy_strerror(res) << std::endl;
        curl_easy_cleanup(curl);
    }
    return readBuffer;
}
*/

int main() {
    try {
        Config cfg = loadConfig("config.json");

        // Luo HTTP-handler (esim. LinHttpHandler)
        auto handler = std::make_shared<LinHttpHandler>();

        // Luo Bridge
        int port = 80;
        Bridge bridge(cfg.bridge_ip, port, cfg.username, handler);

        std::vector<hueplusplus::Light> lightsAll = bridge.lights().getAll();
        std::vector<hueplusplus::Light> lights;

        if (lightsAll.empty()) {
            std::cerr << "Sillalla ei näyttäisi olevan yhtään valoa." << std::endl;
            return 1;
        }

        std::cout << "Löytyi " << lightsAll.size() << " valoa. Aloitetaan random_white..." << std::endl;

        for (auto& lightAll : lightsAll) {
            std::cout << "Valo ID: " << lightAll.getId() << ", Nimi: " << 
            lightAll.getName() << "Värin hallinta:" << lightAll.hasColorControl() << std::endl;
            if (lightAll.hasColorControl()) {
                lights.push_back(lightAll);
            }
        }
        if (lights.empty()) {
            std::cerr << "Sillalla ei näyttäisi olevan yhtään värillistä valoa." << std::endl;
            return 1;
        }

        int hue = 0;
        int sat = 0; // 254;
        int bri = 254;

        for (auto& light : lights) {
            // light.transaction().off().setColorHue(hue).setColorSaturation(sat).setBrightness(briStart).commit();
             // Aseta siirtymäaika 1 desisekuntiin (100 ms)
            light.off();
            // light.setColorHue(hue);
            // light.setColorSaturation(sat);
            // light.setBrightness(briStart);
            // light.on(true);

        }

        for (auto& light : lights) {
            light.transaction().setOn(true).setColorHue(hue).setColorSaturation(sat).setBrightness(bri).commit();
            // light.on(true);
            // light.setColorHue(hue);
            // light.setColorSaturation(sat);
            // light.setBrightness(briStart);
            // light.on(true);

        }

        // Satunnaisgeneraattori 0–1
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> dis_light(1, lights.size());
        std::uniform_int_distribution<> dis_hue(0, 65535);
        std::uniform_int_distribution<> dis_sat(0, 254);
        std::uniform_int_distribution<> dis_bri(0, 254);

        while(true) {
            // for (auto& light : lights) {
                // if(dis(gen)) {
                    // int new_hue = dis_hue(gen);
                    // std::cout << "Vaihdetaan valo ID " << light.getId() << " väriin " << new_hue << std::endl;
                    // light.transaction().setOn(true).setColorHue(new_hue).commit();
                    for (unsigned int t=0; t<lights.size(); t++) {
                        // std::cout << "Vaihdetaan valo ID " << lights[t].getId() << " väriin " << dis_hue(gen) << std::endl;
                        lights[t].transaction().
                        setOn(true).
                        setColorHue(dis_hue(gen)).
                        setColorSaturation(dis_sat(gen)).
                        setBrightness(dis_bri(gen)).
                        commit();
                        // lights[dis_light(gen) - 1].transaction().setColorHue(dis_hue(gen)).setColorSaturation(dis_sat(gen)).setBrightness(dis_bri(gen)).commit();
                    }
                    // light.setColorHue(dis_hue(gen));
                    // light.on(true);
                // }
                // else {
                //     light.off(); // Vaihda valo päälle tai pois satunnaisesti
                // }
                std::this_thread::sleep_for(std::chrono::milliseconds(150)); // Odota 10 sekuntia ennen seuraavaa vaihtoa

            }
            // std::this_thread::sleep_for(std::chrono::milliseconds(30)); // Odota 10 sekuntia ennen seuraavaa vaihtoa
        // }

    } catch(const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
/*
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> dis_light(1, lights.size());
        std::uniform_int_distribution<> dis_hue(0, 65535);
        std::uniform_int_distribution<> dis_sat(0, 254);
        std::uniform_int_distribution<> dis_bri(0, 254);

        while(true) {
            lights[dis_light(gen) - 1].transaction().setColorHue(dis_hue(gen)).setColorSaturation(dis_sat(gen)).setBrightness(dis_bri(gen)).commit();
            std::this_thread::sleep_for(std::chrono::milliseconds(30));
        }   

        */ 
       