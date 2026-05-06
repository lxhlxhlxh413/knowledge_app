#pragma once
#include <string>
namespace kb{ class Encryptor{ public: bool encrypt(const std::string& data,std::string& out); bool decrypt(const std::string& data,std::string& out); }; }
