#include "nlohmann/json.hpp"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using json = nlohmann::json;

struct Node {
	std::string label;
    	std::string value;
};

namespace Cli {
	// if you ever ask why i named the project "cpp_data_store", idk, dont ask.
	constexpr const char* DATA_DIR = "/home/g4lice/.local/share/cpp_data_store/";
	constexpr const char* DATA_FILE = "cpp_data_store.json";

	// this file will store the last id for our node
	constexpr const char* IDX_FILE = "idx";
	
	std::vector<Node> vec;

	void clear_terminal() {
		system("clear");
	}

	void print_help() {
				std::cout << "available: " << '\n';
		std::cout << "\t add: if you want to add something." << '\n';
		std::cout << "\t get: if you want to view something." << '\n';
		std::cout << "\t del: if you want to delete something." << '\n';
		std::cout << "usage: " << '\n';
		std::cout << "\t sd add <key>" << '\n';
		std::cout << "\t sd get <key>" << '\n'; 
		std::cout << "\t sd del <key>" << '\n';
	}

	void run_cli(const char* e_key, const char* cmd) {
		//std::cout << "run_cli: key: " << e_key << '\n';

		const auto key_exists = [&]() -> int8_t {
			// return types:
			// 	-2: empty file
			// 	-1: error
			// 	0: success, key exists in other word
			// 	1: nope, the key doesnt exists.
			std::ifstream file_to_r((std::string(DATA_DIR) + DATA_FILE).c_str());
			if(file_to_r.is_open()) {
				// check if is the file empty or not;
				if(file_to_r.peek() == std::ifstream::traits_type::eof()) {
					file_to_r.close();
					return -2;
				}
				json j = json::parse(file_to_r, nullptr, false); // false = dont throw exception
										 // so we can use the "is_discarded" func to check 
										 // if smth went wrong or not
				if(j.is_discarded()) {
					std::cerr << "invalid json (i guess?)" << '\n';
					file_to_r.close();
					return (int8_t)-1;
				}
			
				const int8_t res = (j.contains(e_key) && j[e_key].is_object()) ? 0 : 1;
				file_to_r.close();
				return res;
			}
			
			file_to_r.close();
			return (int8_t)-1;
		};
		if((std::string)cmd == "add") {
		const int8_t r_key_exists = key_exists();
		if(r_key_exists == -2) {
			std::cout << "file is empty, so the key doesnt exists, whatever." << '\n';
		}
		else if (r_key_exists == -1) {
			std::cout << "opps! something went wrong while checking if the key exists or not." << '\n';
			return;
		} else if(r_key_exists == 0) {
			std::cout << "opps! the key " << "\"" << e_key << "\" is already exists." << '\n';
			return;
		}
			while(true) {
				Node node;
				std::cout << "leave the label empty to break the loop." << '\n';
				std::cout << "label: ";

				std::string label;
				std::getline(std::cin, label);
				if(label.empty()) {
					std::cout << "label is empty, exiting..." << '\n';
					break;
				}

				std::cout << "value: ";
				std::string value;
				std::getline(std::cin, value);
				node.label = label.c_str();
				node.value = value.c_str();

				vec.push_back(node);
			}

			json j;
			std::ifstream file_to_r(((std::string)DATA_DIR + DATA_FILE).c_str());
			if(file_to_r.is_open() && file_to_r.peek() != std::ifstream::traits_type::eof()) {
				j = json::parse(file_to_r, nullptr, false);
			}
			if(j.is_discarded()) {
				std::cout << "something wrong with the file. im not going to do anything." << '\n';
				return;
			}
	
			for(const auto& node : vec) {	
				j[e_key][(std::string)node.label] = (std::string)node.value;
			}
				
			file_to_r.close();
			
			std::ofstream file_to_w(((std::string(DATA_DIR) + DATA_FILE)).c_str());
			
			if(file_to_w.is_open()) {
				std::string will_w = j.dump(4);
				file_to_w << will_w;
				file_to_w.close();
				
				std::cout << "written!" << '\n'; 
			} else {
				// something went wrong
				std::cout << "something went wrong and idk what, i couldnt open the file." << '\n';
				return;
			}
		} else if((std::string)cmd == "get") {
			//std::cout << "step 1" << std::endl;
			json j;
			std::ifstream file_to_r(((std::string)DATA_DIR + DATA_FILE).c_str());
			if(!file_to_r.is_open()) {
				std::cout << "opps! i couldnt open the data file :(, check it yourself maybe T_T" << '\n';
				return;
			}
			//std::cout << "step 2" << std::endl;
			if(file_to_r.peek() == std::ifstream::traits_type::eof()) {
				std::cout << "opps! i did open the file but its empty :c" << '\n';
				return;
			}
			//std::cout << "step 3" << std::endl;
			j = json::parse(file_to_r, nullptr, false);
			if(j.is_discarded()) {
				std::cout << "opps! invalid json. check the file yourself." << '\n';
				return;
			}
			const auto is_empty = [&](const std::string& s){
				return std::all_of(s.begin(), s.end(), [](unsigned char c) {
						return std::isspace(c);
						});
			};
			if(is_empty((std::string)e_key) || (std::string)e_key == "all") {
				for(const auto& [k_1, v_1] : j.items()) {
					// k_1: key
					// v_1: object (k: v), so we have to use an insider loop to view the values.
					std::cout << "----------------------------------" << '\n';
					std::cout << (std::string)k_1 << ": " << '\n';
					for(const auto& [k_2, v_2] : v_1.items()) {
						std::cout << '\t' << (std::string)k_2 << " : " << v_2 << '\n';
						//std::cout << "----------------------------------" << '\n';
					}
				}
			} else {

				//std::cout << "step 4" << std::endl;
				if(j.is_object() && !j.contains((std::string)e_key)) {
					std::cout << "key \"" << e_key << "\" not found." << '\n';
					return;
				}
				//std::cout << "step 5" << std::endl;
				const auto& values = j[(std::string)e_key];
				if(values.empty()) {
					std::cout << "opps! i couldnt get the values." << '\n';
					return;
				}
				for (const auto& [k,v] : values.items()) {
					std::cout << (std::string)k << " : " << (std::string)v << '\n';
				}
			}

		} else if((std::string)cmd == "del" || (std::string)cmd == "delete") {
			// read and parse the file first
			json j;
			std::ifstream file_to_r(((std::string)DATA_DIR + DATA_FILE).c_str());
			if(!file_to_r.is_open()) {
std::cout << "opps! couldnt open the file." << '\n';
return;
}
			if(file_to_r.peek() == std::ifstream::traits_type::eof()) {
				std::cout << "file is empty, nothing to read." << '\n';
				return;
}
			j = json::parse(file_to_r, nullptr, false);
			if(j.is_discarded()) {
				std::cout << "invalid json" << '\n';
return;
}
			const uint8_t key_exists = (j.is_object() && j.contains(e_key)) ? 0 : 1;
			std::cout << "read and parsed the file" << '\n';
			if(key_exists != 0) {
				std::cout << "key \"" << e_key << "\" not exists, nothing to delete." << '\n';
				return;
			}
			
			j.erase((std::string)e_key);
			file_to_r.close();
			std::ofstream file_to_w(((std::string)DATA_DIR + DATA_FILE).c_str());
			file_to_w << j.dump(4);
			std::cout << "deleted: \"" << e_key << "\"" << '\n';

}
else {
			std::cout << "only 'add' spported for now.";
			return;
		}

	}
}

void ensure_dir_exists(const char* DATA_DIR, const uint8_t DEBUG){
	if(std::filesystem::exists(DATA_DIR)) {
		if(DEBUG == 0) std::cout << "dir " << DATA_DIR << " exists: true" << '\n';
	} else {
		std::cout << "dir " << DATA_DIR << " exists: false" << '\n';
		std::cout << "creating: " << DATA_DIR << '\n';
		std::error_code ec;
		std::filesystem::create_directories(DATA_DIR, ec);
		if(ec) {
			std::cerr << ec.message() << '\n';
		} else {
			std::cout << "created dir: " << DATA_DIR << '\n';
		}
	}
}

void ensure_file_exists(const char* DATA_FILE, const uint8_t DEBUG) {
		if(std::filesystem::exists(DATA_FILE)) {
		if(DEBUG == 0) std::cout << "file " << DATA_FILE << " exists: true" << '\n';
	} else {
		std::cout << "file " << DATA_FILE << " exists: false" << '\n';
		std::cout << "creating: " << DATA_FILE << '\n';
		std::error_code ec;
		std::ofstream file(DATA_FILE);
		if(!file || file.fail()) {
			std::cout << "something went wrong while creating file: " << DATA_FILE << '\n';
		} else {
			std::cout << "created file: " << DATA_FILE << '\n';
		}
	}
}

bool ensure_correct_arg(const char* arg) {
	const bool cond = (std::string(arg) != "add" && std::string(arg) != "get" && 
			std::string(arg) != "del" && std::string(arg) != "upd");

	return cond == false;
}

int main(int argc, char* argv[]) {
//	Cli::clear_terminal();
	ensure_dir_exists(Cli::DATA_DIR, 1);
	ensure_file_exists((std::string(Cli::DATA_DIR) + std::string(Cli::DATA_FILE)).c_str(), 1);
ensure_file_exists((std::string(Cli::DATA_DIR) + std::string(Cli::IDX_FILE)).c_str(), 1);
	
//std::cout << "Arg size: " << argc << std::endl;

if (argc < 2) {
		std::cout << "-----------------------------------------" << '\n';
		std::cout << "not enough args." << '\n';
		Cli::print_help();
		std::cout << "-----------------------------------------" << '\n';
		return 1; 
	}

	// argv[0] is the program name, so were using argv[1] as the cmd (such as add, get, del, etc, idk)
	const char* cmd = argv[1];
	const bool correct_arg = ensure_correct_arg(cmd);
	
	//std::cout << "Cmd: " << cmd << '\n';

	//std::cout << (correct ? "correct" : "invalid arg") << '\n';
	

	if(correct_arg) {
		if(argc > 2) {
			const char* arg_key = argv[2];
			Cli::run_cli(arg_key, cmd);
		} else {
				std::string e_key;
		std::cout << "key: ";
		std::getline(std::cin, e_key);
		if(std::transform(e_key.begin(), e_key.end(), e_key.begin(), [](unsigned char c){
					return std::tolower(c);
					}); e_key == "all") {
			std::cout << "you cant give a key to this name." << '\n';
			return 1;
		}
		Cli::run_cli(e_key.c_str(), cmd);
		}
	} else {
		std::cout << "invalid arg. spported: add, get, del, upd" << '\n';
		return 1;
	}
}
