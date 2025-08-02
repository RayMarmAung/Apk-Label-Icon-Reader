#include "misc.hpp"
#include "axml_parser.hpp"
#include "arsc_parser.hpp"

#include <thread>

namespace cmd
{
    class cmd_parser
    {
    public:
        cmd_parser()
        {
        }

        void get_device_info(bool log = true)
        {
            std::string cmd = "getprop";
            std::string output = run_command(cmd);
            std::istringstream stream(output);
            std::string line;

            std::map<std::string, std::string> info_map;

            while (std::getline(stream, line))
            {
                line.erase(std::remove_if(line.begin(), line.end(),
                                          [](char c)
                                          { return c == '[' || c == ']'; }),
                           line.end());

                if (!misc::starts_with(line, "ro.") && !misc::starts_with(line, "gsm."))
                    continue;

                std::vector<std::string> str = misc::split(line, ':');
                std::string key = misc::trim(str[0]);
                std::string val = misc::trim(str[1]);

                if (key.empty() || val.empty())
                    continue;

                info_map[key] = val;
            }

            // brand
            {
                std::string brand = misc::get_val_from_map(info_map, ".brand", "ends_with");
                if (!brand.empty())
                    std::cout << "Brand:" << brand << std::endl;
            }

            // model
            {
                std::string model = misc::get_val_from_map(info_map, ".model", "ends_with");
                if (!model.empty())
                    std::cout << "Model:" << model << std::endl;
            }

            // market name
            {
                std::string market_name = misc::get_val_from_map(info_map, ".marketname", "ends_with");
                if (market_name.empty())
                    market_name = misc::get_val_from_map(info_map, ".market.name", "ends_with");
                if (market_name.empty())
                    market_name = misc::get_val_from_map(info_map, ".market.device_name", "ends_with");
                if (!market_name.empty())
                    std::cout << "Market name:" << market_name << std::endl;
            }

            // manufacturer
            {
                std::string manufacturer = misc::get_val_from_map(info_map, ".manufacturer", "ends_with");
                if (!manufacturer.empty())
                    std::cout << "Manufacturer:" << manufacturer << std::endl;
            }

            // vendor model
            {
                std::string vendor_model = misc::get_val_from_map(info_map, ".vendor.model", "ends_with");
                if (!vendor_model.empty())
                    std::cout << "Vendor model:" << vendor_model << std::endl;
            }

            // vendor name
            {
                std::string vendor_name = misc::get_val_from_map(info_map, ".vendor.name", "ends_with");
                if (!vendor_name.empty())
                    std::cout << "Vendor name:" << vendor_name << std::endl;
            }

            // product
            {
                std::string product = misc::get_val_from_map(info_map, "ro.build.product", "matched");
                if (product.empty())
                    product = misc::get_val_from_map(info_map, ".product.name", "ends_with");
                if (product.empty())
                    product = misc::get_val_from_map(info_map, ".product.device", "ends_with");
                if (product.empty())
                    product = misc::get_val_from_map(info_map, ".product.system.name", "ends_with");
                if (!product.empty())
                    std::cout << "Product:" << product << std::endl;
            }

            // platform
            {
                std::string platform = misc::get_val_from_map(info_map, ".platform", "ends_with");
                if (!platform.empty())
                    std::cout << "Platform:" << platform << std::endl;
            }

            // serial
            {
                std::string serial = misc::get_val_from_map(info_map, ".serialno", "ends_with");
                if (!serial.empty())
                    std::cout << "Serial number:" << serial << std::endl;
            }

            // build date
            {
                std::string build_date = misc::get_val_from_map(info_map, ".build.date", "ends_with");
                if (!build_date.empty())
                    std::cout << "Build date:" << build_date << std::endl;
            }

            // build number
            {
                std::string build_number = misc::get_val_from_map(info_map, ".build.version.incremental", "ends_with");
                if (!build_number.empty())
                    std::cout << "Build number:" << build_number << std::endl;
            }

            // display id
            {
                std::string display_id = misc::get_val_from_map(info_map, ".display.id", "ends_with");
                if (!display_id.empty())
                    std::cout << "Display id:" << display_id << std::endl;
            }

            // ota version
            {
                std::string ota_ver = misc::get_val_from_map(info_map, ".version.ota", "ends_with");
                if (!ota_ver.empty())
                    std::cout << "OTA version:" << ota_ver << std::endl;
            }

            // fingerprint
            {
                std::string fingerprint = misc::get_val_from_map(info_map, "ro.build.fingerprint", "matched");
                if (!fingerprint.empty())
                    std::cout << "Fingerprint:" << fingerprint << std::endl;
            }

            // build id
            {
                std::string build_id = misc::get_val_from_map(info_map, "ro.build.id", "matched");
                if (!build_id.empty())
                    std::cout << "Build id:" << build_id << std::endl;
            }

            // realme ui version
            {
                std::string ui_version = misc::get_val_from_map(info_map, ".version.realmeui", "ends_with");
                if (!ui_version.empty())
                    std::cout << "Realme ui:" << ui_version << std::endl;
            }

            // build region
            {
                std::string build_region = misc::get_val_from_map(info_map, ".miui.build.region", "ends_with");
                if (!build_region.empty())
                    std::cout << "MIUI Build region:" << build_region << std::endl;
            }

            // android version
            {
                std::string version = misc::get_val_from_map(info_map, "ro.build.version.release", "matched");
                if (!version.empty())
                    std::cout << "Android version:" << version << std::endl;
            }

            // sdk version
            {
                std::string version = misc::get_val_from_map(info_map, "ro.build.version.sdk", "matched");
                if (!version.empty())
                    std::cout << "SDK version:" << version << std::endl;
            }

            // sec patched
            {
                std::string version = misc::get_val_from_map(info_map, ".version.security_patch", "ends_with");
                if (!version.empty())
                    std::cout << "Security patch:" << version << std::endl;
            }

            // board
            {
                std::string board = misc::get_val_from_map(info_map, ".product.board", "ends_with");
                if (!board.empty())
                    std::cout << "Board:" << board << std::endl;
            }

            // ui
            {
                std::string ui = misc::get_val_from_map(info_map, ".brand.ui", "ends_with");
                if (!ui.empty())
                    std::cout << "User interface:" << ui << std::endl;
            }

            // timezone 
            {
                std::string timezone = misc::get_val_from_map(info_map, ".timezone", "ends_with");
                if (!timezone.empty())
                    std::cout << "Timezone:" << timezone << std::endl;
            }

            // language
            {
                std::string language = misc::get_val_from_map(info_map, ".locale.language", "ends_with");
                if (!language.empty())
                    std::cout << "Language:" << language << std::endl;
            }

            // region
            {
                std::string region = misc::get_val_from_map(info_map, ".locale.region", "ends_with");
                if (!region.empty())
                    std::cout << "Region:" << region << std::endl;
            }
            
        }

        void get_system_info(bool log = true) 
        {
            std::string cmd = "getprop";
            std::string output = run_command(cmd);
            std::istringstream stream(output);
            std::string line;

            std::map<std::string, std::string> info_map;

            while (std::getline(stream, line))
            {
                line.erase(std::remove_if(line.begin(), line.end(),
                                          [](char c)
                                          { return c == '[' || c == ']'; }),
                           line.end());

                if (!misc::starts_with(line, "ro.") && !misc::starts_with(line, "gsm."))
                    continue;

                std::vector<std::string> str = misc::split(line, ':');
                std::string key = misc::trim(str[0]);
                std::string val = misc::trim(str[1]);

                if (key.empty() || val.empty())
                    continue;

                info_map[key] = val;
            }

            // hardware
            {
                std::string hardware = misc::get_val_from_map(info_map, ".hardware", "ends_with");
                if (!hardware.empty())
                    std::cout << "Hardware:" << hardware << std::endl;
            }

            // boot slot
            {
                std::string boot_suffix = misc::get_val_from_map(info_map, ".slot_suffix", "ends_with");
                if (!boot_suffix.empty())
                    std::cout << "Boot slot:" << boot_suffix << std::endl;
            }

            // boot state
            {
                std::string boot_state = misc::get_val_from_map(info_map, ".verifiedbootstate", "ends_with");
                if (!boot_state.empty())
                    std::cout << "Boot state:" << boot_state << std::endl;
            }

            // dm verity
            {
                std::string verity_mode = misc::get_val_from_map(info_map, ".veritymode", "ends_with");
                if (!verity_mode.empty())
                    std::cout << "DM verity:" << verity_mode << std::endl;
            }

            // userdata crypto state
            {
                std::string state = misc::get_val_from_map(info_map, "ro.crypto.state", "matched");
                if (!state.empty())
                    std::cout << "Userdata crypto state:" << state << std::endl;
            }

            // userdata crypto type
            {
                std::string type = misc::get_val_from_map(info_map, "ro.crypto.type", "matched");
                if (!type.empty())
                    std::cout << "Userdata crypto type:" << type << std::endl;
            }

            // cpu abi
            {
                std::string cpu_abi = misc::get_val_from_map(info_map, ".cpu.abi", "ends_with");
                if (!cpu_abi.empty())
                    std::cout << "Cpu abi:" << cpu_abi << std::endl;
            }

            // cpu abilist
            {
                std::string cpu_abilist = misc::get_val_from_map(info_map, ".cpu.abilist", "ends_with");
                if (!cpu_abilist.empty())
                    std::cout << "Cpu abilist:" << cpu_abilist << std::endl;
            }

            // soc
            {
                std::string soc = misc::get_val_from_map(info_map, ".soc.manufacturer", "ends_with");
                if (!soc.empty())
                    std::cout << "Soc:" << soc << std::endl;
            }

            // baseband 
            {
                std::string baseband = misc::get_val_from_map(info_map, ".version.baseband", "ends_with");
                if (!baseband.empty())
                    std::cout << "Baseband:" << baseband << std::endl;
            }

            // chip id
            {
                std::string chipid = misc::get_val_from_map(info_map, ".boot.chipid", "ends_with");
                if (!chipid.empty())
                    std::cout << "Chip id:" << chipid << std::endl;
            }

            // bootloader unlock
            {
                std::string dev_status = misc::get_val_from_map(info_map, ".vbmeta.device_state", "ends_with");
                if (!dev_status.empty())
                    std::cout << "Device state:" << dev_status << std::endl;
            }
        
            
        }

        void get_battery_info(bool log = true) 
        {
            std::string cmd = "dumpsys battery";
            std::string output = run_command(cmd);
            std::istringstream stream(output);
            std::string line;

            std::map<std::string, std::string> info_map;
            while (std::getline(stream, line))
            {
                line = misc::trim(line);
                if (line.find(":") == std::string::npos)
                    continue;

                std::vector<std::string> str = misc::split(line, ':');
                std::string key = misc::trim(str[0]);
                std::string val = misc::trim(str[1]);

                if (key == "AC powered" && val == "true")
                    info_map["Power source"] = "AC";
                else if (key == "USB powered" && val == "true")
                    info_map["Power source"] = "USB";
                else if (key == "Wireless powered" && val == "true")
                    info_map["Power source"] = "Wireless";
                else if (key == "Dock powered" && val == "true")
                    info_map["Power source"] = "Dock";

                else if (key == "status") 
                {
                    if (val == "1")
                        info_map["status"] = "Unknown";
                    else if (val == "2")
                        info_map["status"] = "Charging";
                    else if (val == "3")
                        info_map["status"] = "Discharging";
                    else if (val == "4")
                        info_map["status"] = "Not charging";
                    else if (val == "5")
                        info_map["status"] = "Full charging";
                }
                else if (key == "health") 
                {
                    if (val == "1")
                        info_map["health"] = "Unknown";
                    else if (val == "2")
                        info_map["health"] = "Good";
                    else if (val == "3")
                        info_map["health"] = "Overheat";
                    else if (val == "4")
                        info_map["health"] = "Dead";
                    else if (val == "5")
                        info_map["health"] = "Over voltage";
                    else if (val == "6")
                        info_map["health"] = "Failure";
                    else if (val == "7")
                        info_map["health"] = "Cold battery";
                }
                
                else if (key == "level")
                    info_map["level"] = val;

                else if (key == "voltage")
                {
                    float v = std::stof(val) / 1000;
                    info_map["voltage"] = misc::float_precision(v) + " V";
                }

                else if (key == "temperature") 
                {
                    float v = std::stof(val) / 10;
                    info_map["temperature"] = misc::float_precision(v) + " °C";
                }

                else if (key == "technology") 
                    info_map["technology"] = val;

                else if (key == "Charge counter") 
                {
                    float v = std::stof(val) / 1000;
                    info_map["capacity"] = misc::float_precision(v) + " mAh";
                }
            }

            // level
            {
                std::string level = misc::get_val_from_map(info_map, "level", "matched");
                if (!level.empty())
                    std::cout << "Level:" << level << std::endl;
            }

            // power source
            {
                std::string source = misc::get_val_from_map(info_map, "Power source", "matched");
                if (!source.empty())
                    std::cout << "Power source:" << source << std::endl;
            }

            // status
            {
                std::string status = misc::get_val_from_map(info_map, "status", "matched");
                if (!status.empty())
                    std::cout << "Status:" << status << std::endl;
            }

            // health
            {
                std::string health = misc::get_val_from_map(info_map, "health", "matched");
                if (!health.empty())
                    std::cout << "Health:" << health << std::endl;
            }

            // volt
            {
                std::string voltage = misc::get_val_from_map(info_map, "voltage", "matched");
                if (!voltage.empty())
                    std::cout << "Voltage:" << voltage << std::endl;
            }

            // temperature
            {
                std::string temperature = misc::get_val_from_map(info_map, "temperature", "matched");
                if (!temperature.empty())
                    std::cout << "Temperature:" << temperature << std::endl;
            }

            // capacity
            {
                std::string capacity = misc::get_val_from_map(info_map, "capacity", "matched");
                if (!capacity.empty())
                    std::cout << "Capacity:" << capacity << std::endl;
            }

            // technology
            {
                std::string technology = misc::get_val_from_map(info_map, "technology", "matched");
                if (!technology.empty())
                    std::cout << "Technology:" << technology << std::endl;
            }
        }

        void get_packages_name(const std::string prefix, bool log = true)
        {
            std::string cmd = "pm list packages" + prefix;
            std::string output = run_command(cmd);
            std::istringstream stream(output);
            std::string line;

            int total = 0;
            while (std::getline(stream, line))
            {
                size_t pos = line.find("package:");
                if (pos == std::string::npos)
                    continue;

                std::string package_name = line.substr(pos + 8);
                std::cout << package_name << std::endl;
                total++;
            }
            std::cout << "total:" << total << std::endl;
        }

        void get_packages_running(bool log = true)
        {
            std::vector<std::string> packages = get_running_packages();
            for (const std::string &package : packages)
            {
                if (log)
                    std::cout << package << std::endl;
            }
        }

        void get_packages_bloatwares(bool log = true)
        {
            std::vector<std::string> packages = get_running_packages();
            if (packages.size() == 0)
                return;

            for (const std::string &package : packages)
            {
                std::string cmd = "am force-stop " + package;
                run_command(cmd);
            }

            std::this_thread::sleep_for(std::chrono::milliseconds(15000));

            packages = get_running_packages();
            for (const std::string &package : packages)
            {
                if (log)
                    std::cout << package << std::endl;
            }
        }

        void get_packages_info(const std::string prefix, bool info_only, bool log = true)
        {
            std::string cmd = "pm list packages" + prefix;
            std::string output = run_command(cmd);
            std::istringstream stream(output);
            std::string line;

            int total = 0;

            while (std::getline(stream, line))
            {
                size_t pos = line.find("package:");
                if (pos == std::string::npos)
                    continue;

                std::string package_name = line.substr(pos + 8);
                get_package_info(package_name, info_only, log);
                std::cout << std::endl;
                total++;
            }

            std::cout << "total:" << total << std::endl;
        }

        void get_package_info(const std::string package_name, bool info_only, bool log = true)
        {
            if (log)
                std::cout << "package:" << package_name << std::endl;

            std::vector<std::string> paths = get_apk_paths(package_name, log);
            if (paths.size() == 0)
                return;

            get_apk_source(package_name, paths[0], log);
            get_apk_size(package_name, log);
            get_apk_install_time(package_name, log);

            if (!info_only)
                get_apk_label_icon(paths, log);
        }

    private:
        struct Transform
        {
            double m11 = 1.0, m12 = 0.0;
            double m21 = 0.0, m22 = 1.0;
            double dx = 0.0, dy = 0.0;

            Transform() : m11(1.0), m12(0.0), m21(0.0), m22(1.0), dx(0.0), dy(0.0) {}

            void translate(double tx, double ty)
            {
                dx += tx;
                dy += ty;
            }

            void scale(double sx, double sy)
            {
                m11 *= sx;
                m22 *= sy;
            }

            bool isIdentity() const
            {
                return m11 == 1.0 && m12 == 0.0 &&
                       m21 == 0.0 && m22 == 1.0 &&
                       dx == 0.0 && dy == 0.0;
            }

            Transform operator*(const Transform &other) const
            {
                Transform result;
                result.m11 = m11 * other.m11 + m12 * other.m21;
                result.m12 = m11 * other.m12 + m12 * other.m22;
                result.m21 = m21 * other.m11 + m22 * other.m21;
                result.m22 = m21 * other.m12 + m22 * other.m22;
                result.dx = dx * other.m11 + dy * other.m21 + other.dx;
                result.dy = dx * other.m12 + dy * other.m22 + other.dy;
                return result;
            }

            std::string toSvgMatrix() const
            {
                std::ostringstream ss;
                ss << "matrix(" << m11 << "," << m12 << ","
                   << m21 << "," << m22 << ","
                   << dx << "," << dy << ")";
                return ss.str();
            }
        };

        std::vector<std::string> get_apk_paths(const std::string &package_name, bool log = true)
        {
            std::vector<std::string> apk_paths;

            std::string cmd = "pm path " + package_name;
            std::string output = run_command(cmd);
            std::istringstream stream(output);
            std::string line;

            while (std::getline(stream, line))
            {
                size_t pos = line.find("package:");
                if (pos == std::string::npos)
                    continue;

                std::string path = misc::trim(line.substr(pos + 8));
                if (path.empty())
                    continue;

                if (log)
                    std::cout << "path:" << path << std::endl;

                apk_paths.push_back(path);
            }

            return apk_paths;
        }

        void get_apk_source(const std::string &package_name, const std::string &apk_path, bool log = true)
        {
            std::string cmd = "pm list packages -i " + package_name;
            std::string output = run_command(cmd);
            std::istringstream stream(output);
            std::string line;
            std::string result;
            std::string src;

            while (std::getline(stream, line)) 
            {
                if (line.find("package:" + package_name) == std::string::npos)
                    continue;

                std::string key = "installer=";
                size_t pos = line.find(key);
                if (pos == std::string::npos)
                    return;
                
                src = misc::trim(line.substr(pos + key.length()));
                if (!src.empty())
                    break;
            }

            if (src == "null")
            {
                if (misc::starts_with(apk_path, "/system/preload/"))
                    result = "System Preloaded";
                else if (misc::starts_with(apk_path, "/my_preload/"))
                    result = "System Preloaded";
                else if (misc::starts_with(apk_path, "/system/"))
                    result = "System Integrated";
                else if (misc::starts_with(apk_path, "/product/"))
                    result = "System Integrated";
                else if (misc::starts_with(apk_path, "/apex/"))
                    result = "APEX";
                else if (misc::starts_with(apk_path, "/system_ext/"))
                    result = "OEM-specific system apps";
                else if (misc::starts_with(apk_path, "/vendor/"))
                    result = "Vendor specific system apps";
                else
                    result = "Sideload/Unknown";
            }
            else if (src == "com.google.android.apps.nbu.files")
                result = "Files by Google";
            else if (src == "com.android.vending")
                result = "Google Play Store";
            else if (src == "com.vivo.appstore")
                result = "Vivo App Store";
            else if (src == "com.oppo.market")
                result = "Oppo App Market";
            else if (src == "com.heytap.market")
                result = "ColorOS build";
            else if (src == "com.hauwei.appmarket")
                result = "Huawei AppGallery";
            else if (src == "com.xiaomi.mipicks")
                result = "Xiaomi GetApps";
            else if (src == "com.xiaomi.discover")
                result = "Xiaomi Discover";
            else if (src == "com.lge.lgworld")
                result = "LG SmartWorld";
            else if (src == "com.amazon.venezia")
                result = "Amazon Appstore";
            else if (src == "com.sec.android.app.samsungapps")
                result = "Samsung Galaxy Store";
            else if (src == "com.apkpure.aegon")
                result = "APKPure app";
            else if (src == "com.aptoide.pt")
                result = "Aptoide";
            else
                result = src;

            if (log)
                std::cout << "source:" << result << std::endl;
        }

        void get_apk_size(const std::string &package_name, bool log = true)
        {
            std::string cmd = "dumpsys diskstats";
            std::string output = run_command(cmd);
            std::istringstream stream(output);
            std::string line;

            int index = -1;

            while (std::getline(stream, line))
            {
                if (line.find("Package Names:") != std::string::npos)
                {
                    line = misc::split(line, ':')[1];
                    line.erase(std::remove(line.begin(), line.end(), '['), line.end());
                    line.erase(std::remove(line.begin(), line.end(), ']'), line.end());
                    line.erase(std::remove(line.begin(), line.end(), '\"'), line.end());
                    line = misc::trim(line);
                    std::vector<std::string> packages = misc::split(line, ',');

                    auto it = std::find(packages.begin(), packages.end(), package_name);
                    if (it != packages.end())
                        index = std::distance(packages.begin(), it);
                }
                else if (line.find("App Sizes:") != std::string::npos)
                {
                    if (index == -1)
                        continue;

                    line = misc::split(line, ':')[1];
                    line.erase(std::remove(line.begin(), line.end(), '['), line.end());
                    line.erase(std::remove(line.begin(), line.end(), ']'), line.end());
                    line.erase(std::remove(line.begin(), line.end(), '\"'), line.end());
                    line = misc::trim(line);
                    std::vector<std::string> sizes = misc::split(line, ',');

                    if (sizes.size() <= index)
                        continue;

                    if (log)
                        std::cout << "size:" << sizes[index] << std::endl;
                }
                else if (line.find("App Data Sizes:") != std::string::npos)
                {
                    if (index == -1)
                        continue;

                    line = misc::split(line, ':')[1];
                    line.erase(std::remove(line.begin(), line.end(), '['), line.end());
                    line.erase(std::remove(line.begin(), line.end(), ']'), line.end());
                    line.erase(std::remove(line.begin(), line.end(), '\"'), line.end());
                    line = misc::trim(line);
                    std::vector<std::string> sizes = misc::split(line, ',');

                    if (sizes.size() <= index)
                        continue;

                    if (log)
                        std::cout << "data_size:" << sizes[index] << std::endl;
                }
                else if (line.find("Cache Sizes:") != std::string::npos)
                {
                    if (index == -1)
                        continue;

                    line = misc::split(line, ':')[1];
                    line.erase(std::remove(line.begin(), line.end(), '['), line.end());
                    line.erase(std::remove(line.begin(), line.end(), ']'), line.end());
                    line.erase(std::remove(line.begin(), line.end(), '\"'), line.end());
                    line = misc::trim(line);
                    std::vector<std::string> sizes = misc::split(line, ',');

                    if (sizes.size() <= index)
                        continue;

                    if (log)
                        std::cout << "cache_size:" << sizes[index] << std::endl;
                }
            }
        }

        void get_apk_install_time(const std::string &package_name, bool log = true)
        {
            std::string cmd = "dumpsys package " + package_name + " | grep firstInstallTime";
            std::string output = run_command(cmd);
            std::istringstream stream(output);
            std::string line;
            std::string result;

            while (std::getline(stream, line))
            {
                size_t pos = line.find("firstInstallTime=");
                if (pos != std::string::npos)
                    result = misc::trim(line.substr(pos + 17));
                if (!result.empty())
                    break;
            }

            if (log && !result.empty())
                std::cout << "datetime:" << result << std::endl;
        }

        void get_apk_label_icon(std::vector<std::string> paths, bool log = true)
        {
            bool found = false;
            std::string label, icon, round_icon;

            try
            {
                base_path_.clear();
                dpi_path_.clear();
                base_path_ = paths[0];
                for (const std::string &p : paths)
                {
                    if (p.find("base.apk") != std::string::npos)
                        base_path_ = p;
                    else if (p.find("dpi") != std::string::npos)
                        dpi_path_ = p;
                }

                // parse androidmanifest.xml
                {
                    std::shared_ptr<void> zip = std::shared_ptr<void>(parse_zip_file(base_path_, "AndroidManifest.xml"),
                                                                      [](void *p)
                                                                      { mz_zip_reader_delete(&p); });
                    if (zip == nullptr)
                        throw std::runtime_error("failed to open AndroidManifest.xml");
                    buffered_stream bs(zip.get());
                    auto doc = std::make_unique<tinyxml2::XMLDocument>();
                    axml::axml_parser parser(bs, doc.get(), true);
                    parser.parse();

                    tinyxml2::XMLElement *element = doc->FirstChildElement("manifest");
                    if (element == nullptr)
                        throw std::runtime_error("failed to parse manifest tag");

                    const char *version = element->Attribute("versionName");
                    if (log && version)
                        std::cout << "version:" << version << std::endl;

                    element = element->FirstChildElement("application");

                    const char *label_char = element->Attribute("label");
                    const char *roundIcon_char = element->Attribute("roundIcon");
                    const char *icon_char = element->Attribute("icon");

                    label = label_char ? label_char : std::string();
                    round_icon = roundIcon_char ? roundIcon_char : std::string();
                    icon = icon_char ? icon_char : std::string();

                    if (!label.empty() && !misc::starts_with_type(label))
                    {
                        if (log)
                            std::cout << "name:" << label << std::endl;
                        label.clear();
                    }
                    if (!icon.empty() && !misc::starts_with_type(icon) && icon.find("res/") != std::string::npos)
                    {
                        print_res_data_ref(icon, "icon:", log);

                        icon.clear();
                        round_icon.clear();
                    }
                    if (!round_icon.empty() && !misc::starts_with_type(round_icon) && round_icon.find("res/") != std::string::npos)
                    {
                        print_res_data_ref(icon, "icon:", log);

                        icon.clear();
                        round_icon.clear();
                    }

                    if (label.empty() && icon.empty() && round_icon.empty())
                        return;
                }

                // parse resources.arsc
                {
                    if (base_zip_ != nullptr)
                    {
                        base_zip_.reset();
                        base_zip_ = nullptr;
                    }
                    if (dpi_zip_ != nullptr)
                    {
                        dpi_zip_.reset();
                        dpi_zip_ = nullptr;
                    }

                    base_zip_ = std::shared_ptr<void>(parse_zip_file(base_path_, "resources.arsc"),
                                                      [](void *p)
                                                      { mz_zip_reader_delete(&p); });
                    if (base_zip_ == nullptr)
                        throw std::runtime_error("failed to open resources.arsc");

                    base_strm_.set_zip(base_zip_.get());
                    base_parser_.set_buffered_stream(&base_strm_);
                    if (!base_parser_.parse())
                        throw std::runtime_error("failed to parse resources.arsc");

                    if (misc::starts_with_type(label))
                    {
                        label = resolve_res_ref(label, false);
                        if (log && !label.empty())
                            std::cout << "name:" << label << std::endl;
                    }

                    if (!icon.empty() && misc::starts_with_type(icon))
                        get_icon(icon, found, log);

                    if (!found && !round_icon.empty() && misc::starts_with_type(round_icon))
                        get_icon(round_icon, found, log);
                }
            }
            catch (std::exception &e)
            {
            }
        }

        void get_icon(std::string str, bool &found, bool log = true)
        {
            uint32_t id = misc::getNumber(str);
            if (id == 0)
                return;

            str = resolve_res_ref(str, true);
            if (!misc::ends_with(str, ".xml"))
            {
                print_res_data_ref(str, "icon:", log);
                found = true;
            }
            else if (misc::ends_with(str, ".xml"))
            {
                get_icon_xml(str, found, log);
            }
            else
            {
                // get_icon_hdpi(paths, id, found, log);
            }
        }

        void get_icon_xml(const std::string file, bool &found, bool log = true)
        {
            void *zip = nullptr;

            try
            {
                zip = parse_zip_file(base_path_, file);
                if (zip == nullptr && !dpi_path_.empty())
                    zip = parse_zip_file(dpi_path_, file);
                if (zip == nullptr)
                    throw std::runtime_error("failed to open res file");

                buffered_stream bs(zip);
                auto doc = std::make_unique<tinyxml2::XMLDocument>();
                axml::axml_parser parser(bs, doc.get(), false);
                parser.parse();

                tinyxml2::XMLElement *element = doc->FirstChildElement();
                if (strcmp(element->Name(), "vector") == 0)
                {
                    layerContent content = {};
                    parse_vector_layer(element, content);

                    if (content.type == "vector")
                    {
                        std::string result = base64_encode(std::vector<char>(content.source.begin(), content.source.end()));
                        if (log)
                            std::cout << "vector:" << result << std::endl;
                        found = true;
                    }
                }
                else if (strcmp(element->Name(), "adaptive-icon") == 0)
                {
                    layerContent fg_content = parse_layer(element->FirstChildElement("foreground"));
                    if (print_layer(fg_content, "fg", log))
                    {
                        layerContent bg_content = parse_layer(element->FirstChildElement("background"));
                        print_layer(bg_content, "bg", log);
                        found = true;
                    }
                }
            }
            catch (std::exception &e)
            {
            }

            if (zip)
            {
                mz_zip_reader_entry_close(zip);
                mz_zip_reader_close(zip);
                mz_zip_reader_delete(&zip);
            }
        }

        bool print_layer(layerContent layer, std::string name, bool log = true)
        {
            if (layer.type == "color")
            {
                if (layer.source.size() == 8)
                {
                    if (log)
                        std::cout << name + "_color:" << "#" + layer.source << std::endl;
                    return true;
                }
                else if (layer.source.empty())
                {
                    if (log)
                        std::cout << name + "_color:" << "#ffffff" << std::endl;
                    return true;
                }
            }
            else if (layer.type == "drawable" || layer.type == "bitmap")
            {
                if (layer.source.size() == 8)
                {
                    if (log)
                        std::cout << name + "_color:" << "#" + layer.source << std::endl;
                    return true;
                }
                else if (layer.source.empty())
                {
                    if (log)
                        std::cout << name + "_color:" << "#ffffffff" << std::endl;
                    return true;
                }
                else if (!misc::ends_with(layer.source, ".xml"))
                {
                    if (!layer.insetPercentage.empty() && log)
                        std::cout << name + "_inset:" << layer.insetPercentage << std::endl;

                    print_res_data_ref(layer.source, name + "_image:", log);
                    return true;
                }
                else if (misc::ends_with(layer.source, ".xml"))
                {
                    if (!layer.insetPercentage.empty() && log)
                        std::cout << name + "_inset:" << layer.insetPercentage << std::endl;

                    void *zip = nullptr;

                    try
                    {
                        zip = parse_zip_file(base_path_, layer.source);
                        if (zip == nullptr && !dpi_path_.empty())
                            zip = parse_zip_file(dpi_path_, layer.source);
                        if (zip == nullptr)
                            throw std::runtime_error("failed to open res file");

                        buffered_stream bs(zip);
                        auto doc = std::make_unique<tinyxml2::XMLDocument>();
                        axml::axml_parser xml_parser(bs, doc.get(), false);
                        xml_parser.parse();

                        layerContent tmpLayer = parse_layer(doc->FirstChildElement());
                        return print_layer(tmpLayer, name, log);
                    }
                    catch (std::exception &e)
                    {
                    }

                    if (zip)
                    {
                        mz_zip_reader_entry_close(zip);
                        mz_zip_reader_close(zip);
                        mz_zip_reader_delete(&zip);
                    }
                }
            }
            else if (layer.type == "vector")
            {
                if (!layer.insetPercentage.empty() && log)
                    std::cout << name + "_inset:" << layer.insetPercentage << std::endl;

                std::string result = base64_encode(std::vector<char>(layer.source.begin(), layer.source.end()));
                if (log)
                    std::cout << name + "_vector:" << result << std::endl;
                return true;
            }
            else if (layer.type == "layer-list")
            {
                if (layer.layerItems.size() == 0)
                    return false;

                if (!layer.insetPercentage.empty() && log)
                    std::cout << name + "_inset:" << layer.insetPercentage << std::endl;

                int count = 0;
                for (int i = 0; i < layer.layerItems.size(); i++)
                {
                    std::string item = layer.layerItems[i];
                    if (!misc::ends_with(item, ".xml"))
                    {
                        std::string print_name = name + "_image" + std::to_string(i) + ":";
                        print_res_data_ref(item, print_name, log);
                        count++;
                    }
                    else if (misc::ends_with(item, ".xml"))
                    {
                        void *zip = nullptr;

                        try
                        {
                            zip = parse_zip_file(base_path_, item);
                            if (zip == nullptr && !dpi_path_.empty())
                                zip = parse_zip_file(dpi_path_, item);
                            if (zip == nullptr)
                                throw std::runtime_error("failed to open res file");

                            buffered_stream bs(zip);
                            auto doc = std::make_unique<tinyxml2::XMLDocument>();
                            axml::axml_parser xml_parser(bs, doc.get(), false);
                            xml_parser.parse();

                            layerContent tmpLayer = parse_layer(doc->FirstChildElement());

                            std::string result = base64_encode(std::vector<char>(tmpLayer.source.begin(), tmpLayer.source.end()));
                            if (log)
                                std::cout << name + "_vector" + std::to_string(i) + ":" << result << std::endl;
                            count++;
                        }
                        catch (std::exception &e)
                        {
                        }

                        if (zip)
                        {
                            mz_zip_reader_entry_close(zip);
                            mz_zip_reader_close(zip);
                            mz_zip_reader_delete(&zip);
                        }
                    }
                }

                if (count > 1)
                    return true;
            }
            else if (layer.type == "inset")
            {
                if (!layer.insetPercentage.empty() && log)
                    std::cout << name + "_inset:" << layer.insetPercentage << std::endl;
                return true;
            }

            return false;
        }

        layerContent parse_layer(tinyxml2::XMLElement *layerElem)
        {
            layerContent layer;
            if (layerElem == nullptr)
                return layer;

            const char *name = layerElem->Name();
            if (strcmp(name, "vector") == 0)
            {
                parse_vector_layer(layerElem, layer);
                return layer;
            }
            else if (strcmp(name, "inset") == 0)
            {
                parse_inset_layer(layerElem, layer);
                return layer;
            }
            else if (strcmp(name, "shape") == 0)
            {
                parse_shape_layer(layerElem, layer);
                return layer;
            }
            else if (strcmp(name, "bitmap") == 0)
            {
                layer.type = "bitmap";
                const char *src = layerElem->Attribute("src");
                if (src)
                    layer.source = resolve_res_ref(src, true);
            }
            else if (strcmp(name, "layer-list") == 0)
            {
                layer.type = "layer-list";
                for (tinyxml2::XMLElement *item = layerElem->FirstChildElement("item");
                     item; item = item->NextSiblingElement("item"))
                {
                    const char *ref = item->Attribute("drawable");
                    if (ref)
                    {
                        std::string str = resolve_res_ref(ref, true);
                        layer.layerItems.push_back(str);
                    }
                }
                return layer;
            }

            const char *drawable = layerElem->Attribute("drawable");
            if (drawable)
            {
                parse_inset_layer(layerElem, layer);
                return layer;
            }

            tinyxml2::XMLElement *color = layerElem->FirstChildElement("color");
            if (color)
            {
                const char *val = color->Attribute("color");
                if (val)
                {
                    layer.type = "color";
                    layer.source = resolve_res_ref(val, false);
                    return layer;
                }
            }

            for (const char *tag : {"bitmap", "vector"})
            {
                tinyxml2::XMLElement *sub = layerElem->FirstChildElement(tag);
                if (sub)
                {
                    const char *src = sub->Attribute("src");
                    if (src)
                    {
                        layer.type = tag;
                        layer.source = resolve_res_ref(src, true);
                    }

                    if (strcmp(tag, "vector") == 0)
                        parse_vector_layer(sub, layer);

                    return layer;
                }
            }

            // Case 4: <inset drawable="..." inset="...%">
            tinyxml2::XMLElement *inset = layerElem->FirstChildElement("inset");
            if (inset)
            {
                parse_inset_layer(inset, layer);
                return layer;
            }

            tinyxml2::XMLElement *list = layerElem->FirstChildElement("layer-list");
            if (list)
            {
                layer.type = "layer-list";
                for (tinyxml2::XMLElement *item = list->FirstChildElement("item");
                     item; item = item->NextSiblingElement("item"))
                {
                    const char *ref = item->Attribute("drawable");
                    if (ref)
                    {
                        std::string str = resolve_res_ref(ref, true);
                        layer.layerItems.push_back(str);
                    }
                }
                return layer;
            }

            return layer;
        }

        std::string generate_path_element(tinyxml2::XMLElement *path, int &gCount, Transform transform = {})
        {
            std::string d = path->Attribute("pathData") ? path->Attribute("pathData") : "";
            d.erase(0, d.find_first_of("MLCQAZmlcqaz")); // crude mimic of regex match

            std::string gradient;
            std::string fill = "#000000";
            double fillOpacity = 1.0;

            if (const char *fc = path->Attribute("fillColor"))
            {
                std::string code = std::string(fc);
                if (misc::starts_with(code, "type1"))
                {
                    fill = resolve_res_ref(code, false);
                    if (misc::ends_with(fill, ".xml"))
                    {
                        gradient = parse_vector_color(fill, gCount);
                        fill = "url(#gradient_color_" + std::to_string(gCount) + ")";
                        gCount++;
                    }
                    else
                    {
                        fill = "#" + fill.substr(2);
                    }
                }
                else
                {
                    fill = misc::extract_color_hex(code);
                }
            }
            if (const char *fa = path->Attribute("fillAlpha"))
                fillOpacity = std::atof(fa);

            std::string stroke;
            double strokeOpacity = 1.0;
            std::string strokeWidth = "1";
            std::string cap, join;

            if (const char *sc = path->Attribute("strokeColor"))
            {
                std::string code = std::string(sc);
                if (misc::starts_with(code, "type1"))
                {
                    stroke = resolve_res_ref(code, false);
                    if (misc::ends_with(stroke, ".xml"))
                    {
                        gradient = parse_vector_color(fill, gCount);
                        stroke = "url(#gradient_color_" + std::to_string(gCount) + ")";
                        gCount++;
                    }
                    else
                    {
                        stroke = "#" + stroke.substr(2);
                    }
                }
                else
                {
                    stroke = misc::extract_color_hex(code);
                }
            }
            if (const char *sa = path->Attribute("strokeAlpha"))
                strokeOpacity = std::atof(sa);
            if (const char *sw = path->Attribute("strokeWidth"))
                strokeWidth = sw;

            if (const char *capVal = path->Attribute("strokeLineCap"))
            {
                int v = std::atoi(capVal);
                cap = (v == 0) ? "butt" : (v == 1) ? "square"
                                                   : "round";
            }
            if (const char *joinVal = path->Attribute("strokeLineJoin"))
            {
                int v = std::atoi(joinVal);
                join = (v == 0) ? "miter" : (v == 1) ? "bevel"
                                                     : "round";
            }

            std::ostringstream ts;

            if (!gradient.empty())
                ts << gradient << "\n";

            if (!transform.isIdentity())
                ts << "<g transform=\"" << transform.toSvgMatrix() << "\">\n";

            ts << "<path d=\"" << d << "\" "
               << "fill=\"" << fill << "\" fill-opacity=\"" << fillOpacity << "\" ";
            if (!stroke.empty())
            {
                ts << "stroke=\"" << stroke << "\" stroke-opacity=\"" << strokeOpacity << "\" "
                   << "stroke-width=\"" << strokeWidth << "\" ";
            }
            if (!cap.empty())
                ts << "stroke-linecap=\"" << cap << "\" ";
            if (!join.empty())
                ts << "stroke-linejoin=\"" << join << "\" ";
            ts << "/>\n";

            if (!transform.isIdentity())
                ts << "</g>\n";

            return ts.str();
        }

        void process_group(tinyxml2::XMLElement *group, std::ostringstream &stream, int &gCount, Transform parentTransform = {})
        {
            Transform local;
            double sx = group->DoubleAttribute("scaleX", 1.0);
            double sy = group->DoubleAttribute("scaleY", 1.0);
            double tx = group->DoubleAttribute("translateX", 0.0);
            double ty = group->DoubleAttribute("translateY", 0.0);
            local.translate(tx, ty);
            local.scale(sx, sy);

            Transform combined = parentTransform * local;

            for (tinyxml2::XMLElement *child = group->FirstChildElement(); child; child = child->NextSiblingElement())
            {
                std::string tag = child->Name();
                if (tag == "group")
                {
                    process_group(child, stream, gCount, combined);
                }
                else if (tag == "path")
                {
                    std::string pathSvg = generate_path_element(child, gCount, combined);
                    stream << pathSvg;
                }
                else if (tag == "clip-path")
                {
                    // Optional: handle clip-path if needed
                }
            }
        }

        void parse_vector_layer(tinyxml2::XMLElement *element, layerContent &layer)
        {
            layer.type = "vector";

            std::string width = std::string(element->Attribute("width"));
            std::string height = std::string(element->Attribute("height"));

            // Strip "dip" suffix manually
            auto stripDip = [](std::string &val)
            {
                size_t pos = val.find("dip");
                if (pos != std::string::npos)
                    val.erase(pos, 3);
            };
            stripDip(width);
            stripDip(height);

            std::string viewportWidth = element->Attribute("viewportWidth");
            std::string viewportHeight = element->Attribute("viewportHeight");

            std::ostringstream stream;
            stream << "<svg xmlns=\"http://www.w3.org/2000/svg\" "
                   << "width=\"" << width << "\" height=\"" << height << "\" "
                   << "viewBox=\"0 0 " << viewportWidth << " " << viewportHeight << "\">\n";

            int gCount = 0;

            for (tinyxml2::XMLElement *child = element->FirstChildElement();
                 child; child = child->NextSiblingElement())
            {
                std::string tag = child->Name();
                if (tag == "path")
                    stream << generate_path_element(child, gCount);
                else if (tag == "group")
                    process_group(child, stream, gCount);
            }

            stream << "</svg>";
            layer.source = stream.str();
        }

        void parse_inset_layer(tinyxml2::XMLElement *element, layerContent &layer)
        {
            layer.type = "inset";

            const char *percent = element->Attribute("inset");
            if (percent)
                layer.insetPercentage = percent;

            const char *insetLeft = element->Attribute("insetLeft");
            if (insetLeft)
                layer.insetPercentage = insetLeft;

            const char *insetRight = element->Attribute("insetRight");
            if (insetRight)
                layer.insetPercentage = insetRight;

            const char *insetTop = element->Attribute("insetTop");
            if (insetTop)
                layer.insetPercentage = insetTop;

            const char *insetBottom = element->Attribute("insetBottom");
            if (insetBottom)
                layer.insetPercentage = insetBottom;

            const char *drawable = element->Attribute("drawable");
            if (drawable)
            {
                layer.type = "drawable";
                layer.source = resolve_res_ref(drawable, true);
            }

            tinyxml2::XMLElement *vector = element->FirstChildElement("vector");
            if (vector)
                parse_vector_layer(vector, layer);
        }

        void parse_shape_layer(tinyxml2::XMLElement *element, layerContent &layer)
        {
            const char *shape = element->Name();
            if (strcmp(shape, "shape") == 0)
            {
                int shapeType = element->IntAttribute("shape", 0);

                // Strip "dip" suffix manually
                auto stripDip = [](const char *val) -> std::string
                {
                    if (!val)
                        return std::string();
                    std::string str(val);
                    size_t pos = str.find("dip");
                    return (pos != std::string::npos) ? str.substr(0, pos) : str;
                };

                std::string width = stripDip(element->Attribute("width"));
                if (width.empty())
                    width = "256";
                std::string height = stripDip(element->Attribute("height"));
                if (height.empty())
                    height = "256";

                const tinyxml2::XMLElement *solid = element->FirstChildElement("solid");
                const tinyxml2::XMLElement *gradient = element->FirstChildElement("gradient");

                std::ostringstream stream;
                stream << "<svg xmlns=\"http://www.w3.org/2000/svg\" "
                       << "width=\"" << width << "\" height=\"" << height
                       << "\" viewBox=\"0 0 " << width << " " << height << "\">\n";

                std::string fill;
                if (gradient)
                {
                    std::string startHex = misc::extract_color_hex(gradient->Attribute("startColor"));
                    std::string endHex = misc::extract_color_hex(gradient->Attribute("endColor"));

                    int type = gradient->IntAttribute("type", 0);

                    if (type == 0)
                    {
                        int angle = gradient->IntAttribute("angle", 90);
                        std::string x1 = "0.5", y1 = "0", x2 = "0.5", y2 = "1";
                        if (angle == 0)
                        {
                            x1 = "0";
                            y1 = "0.5";
                            x2 = "1";
                            y2 = "0.5";
                        }
                        else if (angle == 45)
                        {
                            x1 = "0";
                            y1 = "1";
                            x2 = "1";
                            y2 = "0";
                        }
                        else if (angle == 90)
                        {
                            x1 = "0.5";
                            y1 = "0";
                            x2 = "0.5";
                            y2 = "1";
                        }
                        else if (angle == 135)
                        {
                            x1 = "1";
                            y1 = "1";
                            x2 = "0";
                            y2 = "0";
                        }
                        else if (angle == 180)
                        {
                            x1 = "1";
                            y1 = "0.5";
                            x2 = "0";
                            y2 = "0.5";
                        }
                        else if (angle == 225)
                        {
                            x1 = "1";
                            y1 = "0";
                            x2 = "0";
                            y2 = "1";
                        }
                        else if (angle == 270)
                        {
                            x1 = "0.5";
                            y1 = "1";
                            x2 = "0.5";
                            y2 = "0";
                        }
                        else if (angle == 315)
                        {
                            x1 = "0";
                            y1 = "0";
                            x2 = "1";
                            y2 = "1";
                        }

                        stream << "  <defs>\n"
                               << "    <linearGradient id=\"gradient_color\" x1=\"" << x1
                               << "\" y1=\"" << y1 << "\" x2=\"" << x2 << "\" y2=\"" << y2 << "\">\n"
                               << "      <stop offset=\"0%\" stop-color=\"" << startHex << "\" />\n"
                               << "      <stop offset=\"100%\" stop-color=\"" << endHex << "\" />\n"
                               << "    </linearGradient>\n"
                               << "  </defs>\n";
                    }
                    else if (type == 1)
                    {
                        float cx = gradient->FloatAttribute("centerX", 0.5f);
                        float cy = gradient->FloatAttribute("centerY", 0.5f);
                        float r = gradient->FloatAttribute("gradientRadius", 0.5f);

                        stream << "  <defs>\n"
                               << "<radialGradient id=\"grad\" "
                               << "cx=\"" << cx * 100 << "%\" "
                               << "cy=\"" << cy * 100 << "%\" "
                               << "r=\"" << r * 100 << "%\" "
                               << "fx=\"" << cx * 100 << "%\" "
                               << "fy=\"" << cy * 100 << "%\">\n"
                               << "      <stop offset=\"0%\" stop-color=\"" << startHex << "\" />\n"
                               << "      <stop offset=\"100%\" stop-color=\"" << endHex << "\" />\n"
                               << "    </radialGradient>\n"
                               << "  </defs>\n";
                    }

                    fill = "url(#gradient_color)";
                }
                else if (solid)
                {
                    fill = misc::extract_color_hex(solid->Attribute("color"));
                }
                else
                {
                    fill = "#CCCCCC";
                }

                if (shapeType == 0)
                {
                    const tinyxml2::XMLElement *corners = element->FirstChildElement("corners");
                    std::string radius = stripDip(corners ? corners->Attribute("radius") : nullptr);
                    if (radius.empty())
                        radius = "0";

                    // Rectangle with rounded corners if radius is provided
                    stream << "  <rect x=\"0\" y=\"0\" width=\"" << width
                           << "\" height=\"" << height
                           << "\" rx=\"" << radius << "\" ry=\"" << radius
                           << "\" fill=\"" << fill << "\" />\n";
                }
                else if (shapeType == 1)
                {
                    // Ellipse
                    int cx = std::stoi(width) / 2;
                    int cy = std::stoi(height) / 2;
                    stream << "  <ellipse cx=\"" << cx << "\" cy=\"" << cy
                           << "\" rx=\"" << cx << "\" ry=\"" << cy
                           << "\" fill=\"" << fill << "\" />\n";
                }

                stream << "</svg>";

                layer.type = "vector";
                layer.source = stream.str();
            }
        }

        void *parse_zip_file(const std::string path, const std::string file)
        {
            void *zip = 0;
            int32_t err = MZ_OK;

            try
            {
                zip = mz_zip_reader_create();
                if (zip == nullptr)
                    throw std::runtime_error("failed to create zip stream");

                err = mz_zip_reader_open_file(zip, path.data());
                if (err != MZ_OK)
                    throw std::runtime_error("failed to open zip file");

                err = mz_zip_reader_locate_entry(zip, file.data(), false);
                if (err != MZ_OK)
                    throw std::runtime_error("failed to locate file");

                err = mz_zip_reader_entry_open(zip);
                if (err != MZ_OK)
                    throw std::runtime_error("failed to open file");
            }
            catch (std::exception &e)
            {
                if (zip)
                {
                    mz_zip_reader_entry_close(zip);
                    mz_zip_reader_close(zip);
                    mz_zip_reader_delete(&zip);
                    zip = nullptr;
                }
            }

            return zip;
        }

        void print_res_data_ref(std::string filename, std::string outname, bool log = true)
        {
            if (!print_res_data(base_path_, filename, outname, log) && !dpi_path_.empty())
                print_res_data(dpi_path_, filename, outname, log);
        }

        bool print_res_data(const std::string path, std::string filename, std::string outname, bool log = true)
        {
            bool result = true;
            void *zip = 0;
            int32_t err = MZ_OK;

            try
            {
                zip = parse_zip_file(path.data(), filename.data());
                if (zip == nullptr)
                    throw std::runtime_error("failed to open res file");

                mz_zip_file *info = 0;
                err = mz_zip_reader_entry_get_info(zip, &info);
                if (err != MZ_OK)
                    throw std::runtime_error("failed to get res entry info");

                std::vector<char> buff(info->uncompressed_size);
                if (buff.size() < info->uncompressed_size)
                    throw std::runtime_error("failed to allocate memory");

                err = mz_zip_reader_entry_read(zip, buff.data(), info->uncompressed_size);
                if (err != info->uncompressed_size)
                    throw std::runtime_error("failed to read completed res data");

                if (log)
                {
                    std::string result = base64_encode(buff);
                    std::cout << outname << result << std::endl;
                }
            }
            catch (std::exception &e)
            {
                result = false;
            }

            if (zip)
            {
                mz_zip_reader_entry_close(zip);
                mz_zip_reader_close(zip);
                mz_zip_reader_delete(&zip);
            }

            return result;
        }

        std::string parse_vector_color(std::string file, int &gCount)
        {
            void *zip = nullptr;

            try
            {
                zip = parse_zip_file(base_path_, file);
                if (zip == nullptr && !dpi_path_.empty())
                    zip = parse_zip_file(dpi_path_, file);
                if (zip == nullptr)
                    throw std::runtime_error("failed to open xml file");

                buffered_stream bs(zip);
                auto doc = std::make_unique<tinyxml2::XMLDocument>();
                axml::axml_parser parser(bs, doc.get(), false);
                parser.parse();

                tinyxml2::XMLElement *gradient = doc->FirstChildElement("gradient");

                float startX = gradient->FloatAttribute("startX");
                float startY = gradient->FloatAttribute("startY");
                float endX = gradient->FloatAttribute("endX");
                float endY = gradient->FloatAttribute("endY");

                std::vector<GradientStop> stops;
                for (tinyxml2::XMLElement *item = gradient->FirstChildElement("item"); item; item = item->NextSiblingElement("item"))
                {
                    const char *colorStr = item->Attribute("color");             // e.g. "type28/4278221012"
                    uint32_t argb = std::stoul(std::string(colorStr).substr(7)); // skip "type28/"
                    float offset = item->FloatAttribute("offset");
                    stops.push_back({argb, offset});
                }

                std::ostringstream stream;
                stream << "<defs>\n"
                       << "  <linearGradient id=\"gradient_color_" << gCount << "\" "
                       << "x1=\"" << startX << "\" y1=\"" << startY << "\" "
                       << "x2=\"" << endX << "\" y2=\"" << endY << "\" "
                       << "gradientUnits=\"userSpaceOnUse\">\n";

                for (const auto &stop : stops)
                {
                    stream << "    <stop offset=\"" << (stop.offset * 100) << "%\" "
                           << "stop-color=\"" << misc::argb_to_hex(stop.argb) << "\" />\n";
                }

                stream << "  </linearGradient>\n"
                       << "</defs>\n";
                return stream.str();
            }
            catch (std::exception &e)
            {
            }

            if (zip)
            {
                mz_zip_reader_entry_close(zip);
                mz_zip_reader_close(zip);
                mz_zip_reader_delete(&zip);
            }
            return std::string();
        }

        std::string resolve_res_ref(std::string name, bool icon)
        {
            uint32_t main_id = misc::getNumber(name);
            uint32_t id = main_id;
            if (id == 0)
                return std::string();

            name = base_parser_.get_value(id, icon);
            while (misc::validDValue(name))
            {
                id = misc::extractDValue(name);
                if (id == 0)
                    return std::string();
                if (id >> 24 == 0x7F)
                    name = base_parser_.get_value(id, icon);
                else
                    name = resolve_res_sys_ref(id, icon);
            }
            if (!name.empty())
                return name;

            if (!dpi_path_.empty())
            {
                if (dpi_zip_ == nullptr)
                {
                    dpi_zip_ = std::shared_ptr<void>(parse_zip_file(dpi_path_, "resources.arsc"),
                                                     [](void *p)
                                                     { mz_zip_reader_delete(&p); });
                    if (dpi_zip_ != nullptr)
                    {
                        dpi_strm_.set_zip(dpi_zip_.get());
                        dpi_parser_.set_buffered_stream(&dpi_strm_);
                        dpi_parser_.parse();
                    }
                }
                if (dpi_parser_.is_valid())
                {
                    name = dpi_parser_.get_value(main_id, icon);
                    while (misc::validDValue(name))
                    {
                        main_id = misc::extractDValue(name);
                        if (main_id == 0)
                            return std::string();
                        name = dpi_parser_.get_value(main_id, icon);
                    }
                    if (!name.empty())
                        return name;
                }
            }
            return name;
        }
        
        std::string resolve_res_sys_ref(uint32_t id, bool icon)
        {
            std::string name;

            if (sys_zip_ == nullptr)
            {
                sys_zip_ = std::shared_ptr<void>(parse_zip_file("system/framework/framework-res.apk", "resources.arsc"),
                                                 [](void *p)
                                                 { mz_zip_reader_delete(&p); });
                if (sys_zip_ != nullptr)
                {
                    sys_strm_.set_zip(sys_zip_.get());
                    sys_parser_.set_buffered_stream(&sys_strm_);
                    sys_parser_.parse();
                }
            }
            if (sys_parser_.is_valid())
            {
                name = sys_parser_.get_value(id, icon);
                while (misc::validDValue(name))
                {
                    id = misc::extractDValue(name);
                    if (id == 0)
                        return std::string();
                    name = sys_parser_.get_value(id, icon);
                }
            }
            return name;
        }

        std::string run_command(const std::string &cmd)
        {
            std::array<char, 256> buffer;
            std::string result;
            std::unique_ptr<FILE, decltype(&pclose)> pipe(popen(cmd.c_str(), "r"), pclose);
            if (!pipe)
                return std::string();

            while (fgets(buffer.data(), buffer.size(), pipe.get()) != nullptr)
                result += buffer.data();

            return result;
        }

        std::string base64_encode(const std::vector<char> &data)
        {
            static const char *table =
                "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

            std::string encoded;
            size_t i = 0;
            while (i < data.size())
            {
                uint32_t octet_a = i < data.size() ? static_cast<unsigned char>(data[i++]) : 0;
                uint32_t octet_b = i < data.size() ? static_cast<unsigned char>(data[i++]) : 0;
                uint32_t octet_c = i < data.size() ? static_cast<unsigned char>(data[i++]) : 0;

                uint32_t triple = (octet_a << 16) | (octet_b << 8) | octet_c;

                encoded += table[(triple >> 18) & 0x3F];
                encoded += table[(triple >> 12) & 0x3F];
                encoded += (i - 2 < data.size()) ? table[(triple >> 6) & 0x3F] : '=';
                encoded += (i - 1 < data.size()) ? table[triple & 0x3F] : '=';
            }

            return encoded;
        }

        std::vector<std::string> get_running_packages()
        {
            std::string cmd = "dumpsys activity activities";
            std::string output = run_command(cmd);
            std::istringstream stream(output);
            std::string line;

            std::vector<std::string> packages;
            while (std::getline(stream, line))
            {
                if (line.find("mActivityComponent=") == std::string::npos)
                    continue;

                std::vector<std::string> str = misc::split(line, '=');
                std::string package_name = misc::trim(str[1]);
                if (package_name.find("/") != std::string::npos)
                    package_name = misc::trim(misc::split(package_name, '/')[0]);

                if (package_name.find(".launcher") != std::string::npos ||
                     package_name.find("android.systemui") != std::string::npos ||
                     package_name.find("com.miui.home") != std::string::npos)
                    continue;

                if (!misc::contains_vector(packages, package_name))
                    packages.push_back(package_name);
            }

            return packages;
        }

    private:
        std::shared_ptr<void> base_zip_ = nullptr;
        std::shared_ptr<void> dpi_zip_ = nullptr;
        std::shared_ptr<void> sys_zip_ = nullptr;
        buffered_stream base_strm_, dpi_strm_, sys_strm_;
        arsc::arsc_parser base_parser_, dpi_parser_, sys_parser_;
        std::string base_path_, dpi_path_;
    };
}