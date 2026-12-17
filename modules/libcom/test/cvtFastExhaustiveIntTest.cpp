
#include "epicsUnitTest.h"
#include "testMain.h"
#include <cstdint>
#include <limits>
#include <cmath>
#include <iostream>
#include <random>
#include "cvtFast.h"
#include <fmt/fmt-c.h>
#include <fmt/core.h>
#include <chrono>


int testAnInteger(int64_t value, char* dec_epics, char* hex_epics, char* octal_epics, std::string& dec_fmt, std::string& hex_fmt, std::string& octal_fmt){
        dec_fmt.clear();
        hex_fmt.clear();
        octal_fmt.clear();
        fmt::format_to(std::back_inserter(dec_fmt), "{}", value);
        fmt::format_to(std::back_inserter(hex_fmt), "{:#x}", value);
        fmt::format_to(std::back_inserter(octal_fmt), "{:#o}", value);
        
        if(value <= std::numeric_limits<int>::max() && value >= std::numeric_limits<int>::min()) {
            cvtInt32ToString(static_cast<int>(value), dec_epics);
            cvtInt32ToHexString(static_cast<int>(value), hex_epics);
            cvtInt32ToOctalString(static_cast<int>(value), octal_epics);
        }
        else {
            cvtInt64ToString(value, dec_epics);
            cvtInt64ToHexString(value, hex_epics);
            strncpy(octal_epics, octal_fmt.c_str(), 26); // int64 cvtFast octal does not exist for some reason
            octal_epics[octal_fmt.size()] = '\0'; 
        }

        if (dec_fmt != dec_epics) {
            
                std::cout << "Mismatch for decimal: " << value << " external: " << dec_fmt << " epics: " << dec_epics << "\n";
                return 1;
            
        }
        if (hex_fmt != hex_epics) {
            if (value == 0 && strncmp(hex_epics, "0x0", 3) == 0){ //EPICS keeps prefix for 0, fmt does not
                return 0;
            }
            std::cout << "Mismatch for hex: " << value << " external: " << hex_fmt << " epics: " << hex_epics << "\n";
            return 1;
        }
        if (octal_fmt != octal_epics) {
            if (value == 0 && strncmp(octal_epics, "00", 2) == 0){ //EPICS keeps prefix for 0, fmt does not
                return 0;
            }
            std::cout << "Mismatch for octal: " << value << " external: " << octal_fmt << " epics: " << octal_epics << "\n";
            return 1;
        }
        return 0;
}

//test min, max, and up to 1000000 random values per decade
int testBigIntegers(){
    std::string dec_fmt;
    std::string hex_fmt;
    std::string octal_fmt;
    std::random_device rd;
    std::mt19937 gen(rd());
    char dec_epics[26];
    char hex_epics[26];
    char octal_epics[26];
    int64_t min = std::numeric_limits<int64_t>::min();
    int64_t max = std::numeric_limits<int64_t>::max();
    std::uniform_int_distribution<int64_t> dist(min, max);
    int result;
    result = testAnInteger(min, dec_epics, hex_epics, octal_epics, dec_fmt, hex_fmt, octal_fmt);
    result = testAnInteger(max, dec_epics, hex_epics, octal_epics, dec_fmt, hex_fmt, octal_fmt);
    if (result != 0) {
        return result;
    }
    for (int decade = 0; decade <= 18; ++decade) { 
        int64_t start = static_cast<int64_t>(std::pow(10, decade));
        int64_t end = static_cast<int64_t>(std::pow(10, decade + 1));
        for (int i = 0; i < 1000000; ++i) {
            int64_t value = dist(gen) % (end - start) + start;
            result = testAnInteger(value, dec_epics, hex_epics, octal_epics, dec_fmt, hex_fmt, octal_fmt);
            if (result != 0) {
                return result;
            }
        }
    }
    return result;
}

//smaller search space so we can test every integer exhaustively
int testEveryInteger()
{
    std::string dec_fmt;
    std::string hex_fmt;
    std::string octal_fmt;
    char dec_epics[26];
    char hex_epics[26];
    char octal_epics[26];
    std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
    for (std::int64_t value = std::numeric_limits<int>::min();
         value <= std::numeric_limits<int>::max(); ++value) {
        if (testAnInteger(value, dec_epics, hex_epics, octal_epics, dec_fmt, hex_fmt, octal_fmt) != 0) {
            return 1;
        }
    }
    std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now();
    std::chrono::duration<double> elapsed = end - start;
    std::cout << "Elapsed time: " << elapsed.count() << " seconds\n";
    return 0;
}



MAIN(cvtFastExhaustiveIntTest)
{
    testPlan(2);

    testOk(testEveryInteger() == 0, "exhaustive integer test");
    testOk(testBigIntegers() == 0, "big integers test");

    return testDone();
}