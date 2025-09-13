/*
    filedif is a C++ program that compares two files byte by byte and displays the differences, shows bytes that have been added or moved. Reconstructs a copy of second input file with a result of calculated difference.
*/

#include <set>
#include <list>
#include <tuple>
#include <vector>
#include <random>
#include <cstdint>
#include <iostream>
#include <unordered_map>

#include <memory.h>


typedef std::unordered_map<uint64_t, std::list<uint32_t>> HMap;
typedef std::set<std::tuple<uint32_t, uint32_t, uint32_t>> MSet;
typedef std::vector<std::tuple<uint32_t, uint32_t, uint32_t>> MoveVec;


std::random_device rd;
std::uniform_int_distribution<unsigned char> gen_byte(0, 0xff);
std::uniform_int_distribution<int32_t> gen_value(0, 0xfffff);


uint32_t cmp_len_g(std::vector<bool>& sm_dat1, std::vector<bool>& sm_dat2,
                   const std::vector<uint8_t>& dat1, const std::vector<uint8_t>& dat2,
                   const uint32_t ofs1, const uint32_t ofs2, const uint32_t lim1, const uint32_t lim2) {
    const uint8_t* const a = (const uint8_t*)dat1.data();
    const uint8_t* const b = (const uint8_t*)dat2.data();
    
    uint32_t cnt = 0;
    for(uint32_t i = ofs1, j = ofs2; (i < lim1) && (j < lim2); i++, j++) {
        if((0 == sm_dat1[i]) && (0 == sm_dat2[j])) {
            if(a[i] == b[j]) cnt++;
            else break;
        }
        else break;
    }
    
    return cnt;
}
uint32_t cmp_len_l(std::vector<bool>& sm_dat1, std::vector<bool>& sm_dat2,
                   const std::vector<uint8_t>& dat1, const std::vector<uint8_t>& dat2,
                   const int32_t ofs1, const int32_t ofs2, const int32_t lim1, const int32_t lim2) {
    const uint8_t* const a = (const uint8_t*)dat1.data();
    const uint8_t* const b = (const uint8_t*)dat2.data();
    
    uint32_t cnt = 0;
    for(int32_t i = ofs1 - 1, j = ofs2 - 1; (i >= lim1) && (j >= lim2); i--, j--) {
        if((0 == sm_dat1[i]) && (0 == sm_dat2[j])) {
            if(a[i] == b[j]) cnt++;
            else break;
        }
        else break;
    }
    
    return cnt;
}


uint64_t hash16_64_i(const uint8_t* const data) {
    uint64_t hash = 0;
    for(int i = 0; i < 16; i++) hash = (hash << 4) + data[i];
    return hash;
}
uint64_t hash16_64(const uint8_t* const data, uint64_t pr_hash) {
    pr_hash = (pr_hash << 4) + data[15];
    return pr_hash;
}



#define MakeHash64(Size)\
uint64_t hash##Size##_64_i(const uint8_t* const data) {\
    uint64_t hash = 0;\
    for(int i = 0; i < 64; i++) {\
        uint32_t summ = 0;\
        for(uint32_t j = 0; j < (Size) >> 6; j++) summ += data[i + j*64];\
        hash = (hash << 1) + summ;\
    }\
    return hash;\
}\
uint64_t hash##Size##_64(const uint8_t* const data, uint64_t pr_hash) {\
    uint32_t summ = 0;\
    for(uint32_t j = 0; j < (Size) >> 6; j++) summ += data[63 + j*64];\
    pr_hash = (pr_hash << 1) + summ;\
    return pr_hash;\
}

MakeHash64(512);
MakeHash64(4096);



void data_compare(HMap& h_map, MSet& m_set,
                  std::vector<bool>& sm_dat1, std::vector<bool>& sm_dat2,
                  std::vector<uint8_t>& dat1, std::vector<uint8_t>& dat2,
                  const uint32_t dat1_sz, const uint32_t dat2_sz, const uint32_t compare_minimum,
                  uint64_t (*hash_init)(const uint8_t* const),
                  uint64_t (*hash)(const uint8_t* const, uint64_t)) {
    std::vector<std::_List_iterator<uint32_t>> container;
    
    if(dat2_sz > 0) {
        uint64_t h2; h2 = hash_init(dat2.data());
        
        if(0 == sm_dat2[0]) {
            auto res = h_map.find(h2);
            if(res != h_map.end()) {
                for(auto i = res->second.begin(); i != res->second.end(); i++) {
                    if(1 == sm_dat1[*i]) { container.push_back(i); continue; }
                    
                    const uint32_t len = cmp_len_g(sm_dat1, sm_dat2, dat1, dat2, *i, 0, dat1_sz, dat2_sz);

                    if(len >= compare_minimum) {
                        m_set.insert({*i, 0, len});
                        for(uint32_t j = 0; j < len; j++) sm_dat1[*i + j] = sm_dat2[j] = 1;
                        res->second.erase(i);
                        break;
                    }
                }
                
                for(auto k = container.begin(); k != container.end(); k++) res->second.erase(*k);
                container.clear();
            }
        } 
        
        for(uint32_t i = 1; i < dat2_sz; i++) {        
            h2 = hash(dat2.data() + i, h2);
            if(1 == sm_dat2[i]) continue;
            auto res = h_map.find(h2);
            if(res != h_map.end()) {
                for(auto j = res->second.begin(); j != res->second.end(); j++) {
                    if(1 == sm_dat1[*j]) { container.push_back(j); continue; }
                    
                    const uint32_t len_g = cmp_len_g(sm_dat1, sm_dat2, dat1, dat2, *j, i, dat1_sz, dat2_sz);
                    const uint32_t len_l = cmp_len_l(sm_dat1, sm_dat2, dat1, dat2, *j, i, 0, 0);
                    
                    if(len_g + len_l >= compare_minimum) {
                        m_set.insert({*j - len_l, i - len_l, len_g + len_l});
                        for(uint32_t k = 0; k < len_g + len_l; k++) {
                            sm_dat1[*j - len_l + k] = 1;
                            sm_dat2[i - len_l + k] = 1;
                        }
                        res->second.erase(j);
                        break;
                    }                
                }
                
                for(auto k = container.begin(); k != container.end(); k++) res->second.erase(*k);
                container.clear();
            }
        }
    }
    
    h_map.clear();
}
void q_compare(HMap& h_map, MSet& m_set,
          std::vector<bool>& sm_dat1, std::vector<bool>& sm_dat2,
          std::vector<uint8_t>& dat1, std::vector<uint8_t>& dat2,
          const uint32_t dat1_sz, const uint32_t dat2_sz,
          uint64_t (*hash_init)(const uint8_t* const),
          uint64_t (*hash)(const uint8_t* const, uint64_t),
          const uint32_t step) {  
    for(uint32_t i = 0; i < dat1_sz; i += step) {
        uint64_t h1 = hash_init(dat1.data() + i);  
        if(0 == sm_dat1[i]) h_map[h1].push_back(i);
    }

    data_compare(h_map, m_set, sm_dat1, sm_dat2, dat1, dat2, dat1_sz, dat2_sz, step, hash_init, hash);
}
void h_compare(HMap& h_map, MSet& m_set,
          std::vector<bool>& sm_dat1, std::vector<bool>& sm_dat2,
          std::vector<uint8_t>& dat1, std::vector<uint8_t>& dat2,
          const uint32_t dat1_sz, const uint32_t dat2_sz) {      
    if(dat1_sz > 0) {
        uint64_t h1 = hash16_64_i(dat1.data());
        if(0 == sm_dat1[0]) h_map[h1].push_back(0);
        for(uint32_t i = 1; i < dat1_sz; i++) {
            h1 = hash16_64(dat1.data() + i, h1);  
            if(0 == sm_dat1[i]) h_map[h1].push_back(i);
        }
    }
    
    data_compare(h_map, m_set, sm_dat1, sm_dat2, dat1, dat2, dat1_sz, dat2_sz, 16, hash16_64_i, hash16_64);
}
void d_compare(HMap& h_map, MSet& m_set,
          std::vector<bool>& sm_dat1, std::vector<bool>& sm_dat2,
          std::vector<uint8_t>& dat1, std::vector<uint8_t>& dat2,
          const uint32_t dat1_sz, const uint32_t dat2_sz) {
    std::vector<std::_List_iterator<uint32_t>> container;
    
    for(uint32_t i = 0; i < dat1_sz; i++) {
        if(1 == sm_dat1[i]) continue;
        uint32_t value = dat1[i];
        value = (value << 8) | dat1[i + 1];
        value = (value << 8) | dat1[i + 2];
        h_map[value].push_back(i);
    }
    
    for(uint32_t i = 0; i < dat2_sz; i++) { 
        if(1 == sm_dat2[i]) continue;
        uint32_t value = dat2[i];
        value = (value << 8) | dat2[i + 1];
        value = (value << 8) | dat2[i + 2];

        auto res = h_map.find(value);
        if(res != h_map.end()) {
            for(auto j = res->second.begin(); j != res->second.end(); j++) {
                if(1 == sm_dat1[*j]) { container.push_back(j); continue; }
                
                const uint32_t len_g = cmp_len_g(sm_dat1, sm_dat2, dat1, dat2, *j, i, dat1_sz, dat2_sz);
                const uint32_t len_l = cmp_len_l(sm_dat1, sm_dat2, dat1, dat2, *j, i, 0, 0);
                
                if(len_g + len_l >= 3) {
                    m_set.insert({*j - len_l, i - len_l, len_g + len_l});
                    for(uint32_t k = 0; k < len_g + len_l; k++) {
                        sm_dat1[*j - len_l + k] = 1;
                        sm_dat2[i - len_l + k] = 1;
                    }
                    res->second.erase(j);
                    break;
                } 
            }
            
            for(auto k = container.begin(); k != container.end(); k++) res->second.erase(*k);
            container.clear();
        }
    }
    h_map.clear();
}


bool data_test() {
    for(uint32_t i = 0; i < 10000;i++) {
        std::cout << i << "\n";
        const uint32_t dat1_sz = gen_value(rd);
        const uint32_t dat2_sz = gen_value(rd);
        
        std::vector<uint8_t> dat1(dat1_sz + 4096);
        std::vector<uint8_t> dat2(dat2_sz + 4096);
        std::vector<bool> sm_dat1(dat1.size());
        std::vector<bool> sm_dat2(dat2.size());
        std::vector<uint8_t> dat_out(dat2_sz);
        
        for(uint32_t j = 0; j < dat1_sz; j++) dat1[j] = gen_byte(rd);
        for(uint32_t j = 0; j < dat2_sz; j++) dat2[j] = gen_byte(rd);
        
        memset(&dat1[dat1_sz], ' ', 4096);
        memset(&dat2[dat2_sz], ' ', 4096);
        
        
        HMap h_map;
        MSet m_set;
        MoveVec m_vec; 
        
        q_compare(h_map, m_set, sm_dat1, sm_dat2, dat1, dat2, dat1_sz, dat2_sz, hash4096_64_i, hash4096_64, 4096);
        q_compare(h_map, m_set, sm_dat1, sm_dat2, dat1, dat2, dat1_sz, dat2_sz, hash512_64_i, hash512_64, 512);
        h_compare(h_map, m_set, sm_dat1, sm_dat2, dat1, dat2, dat1_sz, dat2_sz);
        d_compare(h_map, m_set, sm_dat1, sm_dat2, dat1, dat2, dat1_sz, dat2_sz); 
        
        
        std::tuple<uint32_t, uint32_t, uint32_t> t;
        for(auto j = m_set.begin(); j != m_set.end(); j++) {
            const uint32_t newPos1 = std::get<0>(t) + std::get<2>(t);
            const uint32_t newPos2 = std::get<1>(t) + std::get<2>(t);
            
            if(newPos1 && newPos2) {
                if((newPos1 == std::get<0>(*j)) && (newPos2 == std::get<1>(*j))) std::get<2>(t) += std::get<2>(*j);
                else { m_vec.push_back(t); t = *j; }
            }
            else t = *j;
        }
        if(std::get<2>(t)) m_vec.push_back(t);
        m_set.clear();
        
        
        for(auto j = m_vec.begin(); j != m_vec.end(); j++) {
            for(uint32_t k = 0; k < std::get<2>(*j); k++) dat_out[std::get<1>(*j) + k] = dat2[std::get<1>(*j) + k];
        }
        m_vec.clear();
        
        
        for(uint32_t j = 0; j < dat2_sz; j++) if(0 == sm_dat2[j]) dat_out[j] = dat2[j];
        for(uint32_t j = 0; j < dat2_sz; j++) {
            if(dat_out[j] != dat2[j]) { std::cerr << "Test failed.\n";  return -1; }
        }
        
        dat1.clear();
        dat2.clear();
        sm_dat1.clear();
        sm_dat2.clear();
        dat_out.clear();
    }
    
    std::cerr << "Test finished.\n"; 
    
    return 0;
}

int main(int argc, char **argv) { 
    if(argc > 1) {
        const std::string test = argv[1];
        if("-test" == test) return data_test();
    }
    if(argc < 4) {
        std::cerr << "Argument error. Low number of expected arguments: " << argc << ". Expected: " << 4 << ".\n";
        std::cerr << "Usage example:\n";
        std::cerr << "Application input_file1 input_file2 output_file\n";
        return -1;
    }
    
    
    const std::string file1_name    = argv[1];
    const std::string file2_name    = argv[2];
    const std::string out_file_name = argv[3];    
    if(file1_name == file2_name) {
        std::cerr << "Argument error. The first and second file names cannot be the same.\n";
        return -1;
    }
    if((file1_name == out_file_name) || (file2_name == out_file_name)) {
        std::cerr << "Name collision. The output file name matches input file.\n";
        return -1;
    }
    

    FILE* file1;
    FILE* file2;       
    if(NULL == (file1 = fopen64(file1_name.c_str(), "rb"))) {
       std::cerr << "Argument error. The specified file could not be found (";
       std::cerr << file1_name << ").\n"; 
       return -1;
    }
    if(NULL == (file2 = fopen64(file2_name.c_str(), "rb"))) {
       std::cerr << "Argument error. The specified file could not be found (";
       std::cerr << file2_name << ").\n"; 
       return -1;
    }   
    
    
    FILE* file_out; 
    if((file_out = fopen64(out_file_name.c_str(), "rb"))) {
       std::cerr << "Name collision. The output file name matches an existing file (";
       std::cerr << out_file_name << ").\n";
       return -1;
    }
    if(NULL == (file_out = fopen64(out_file_name.c_str(), "wb"))) {
        std::cerr << "Disk error. Unable to open the file (";
        std::cerr << out_file_name << ").\n";
        return -1; 
    }
    
    
    fseeko64(file1, 0, SEEK_END);
    fseeko64(file2, 0, SEEK_END);
    ftello64(file1);
    ftello64(file2);
    const uint32_t dat1_sz = ftello64(file1);
    const uint32_t dat2_sz = ftello64(file2);
    
    
    std::vector<uint8_t> dat1(dat1_sz + 4096);
    std::vector<uint8_t> dat2(dat2_sz + 4096);
    std::vector<bool> sm_dat1(dat1_sz);
    std::vector<bool> sm_dat2(dat2_sz);
    std::vector<uint8_t> dat_out(dat2_sz);
    rewind(file1);
    rewind(file2);
    if(dat1_sz != fread(&dat1[0], sizeof(uint8_t), dat1_sz, file1)) {
        std::cerr << "Read error. (" << file1_name << ").\n";
        return -1;
    }
    if(dat2_sz != fread(&dat2[0], sizeof(uint8_t), dat2_sz, file2)) {
        std::cerr << "Read error. (" << file2_name << ").\n";
        return -1;
    }
    memset(&dat1[dat1_sz], ' ', 4096);
    memset(&dat2[dat2_sz], ' ', 4096);

    
    HMap h_map;
    MSet m_set;
    MoveVec m_vec;
    

    q_compare(h_map, m_set, sm_dat1, sm_dat2, dat1, dat2, dat1_sz, dat2_sz, hash4096_64_i, hash4096_64, 4096);
    q_compare(h_map, m_set, sm_dat1, sm_dat2, dat1, dat2, dat1_sz, dat2_sz, hash512_64_i, hash512_64, 512);
    h_compare(h_map, m_set, sm_dat1, sm_dat2, dat1, dat2, dat1_sz, dat2_sz);
    d_compare(h_map, m_set, sm_dat1, sm_dat2, dat1, dat2, dat1_sz, dat2_sz);      
    
    
    std::tuple<uint32_t, uint32_t, uint32_t> t;
    for(auto i = m_set.begin(); i != m_set.end(); i++) {
        const uint32_t newPos1 = std::get<0>(t) + std::get<2>(t);
        const uint32_t newPos2 = std::get<1>(t) + std::get<2>(t);
        
        if(newPos1 && newPos2) {
            if((newPos1 == std::get<0>(*i)) && (newPos2 == std::get<1>(*i))) std::get<2>(t) += std::get<2>(*i);
            else { m_vec.push_back(t); t = *i; }
        }
        else t = *i;
    }
    if(std::get<2>(t)) m_vec.push_back(t);
    m_set.clear();
    
    
    std::cout << "Move:\n";
    for(auto i = m_vec.begin(); i != m_vec.end(); i++) {
        std::cout << std::get<0>(*i) << " " << std::get<1>(*i) << " " << std::get<2>(*i) << "\n";
        for(uint32_t j = 0; j < std::get<2>(*i); j++) dat_out[std::get<1>(*i) + j] = dat2[std::get<1>(*i) + j];
    }
    m_vec.clear();    
    std::cout << "\n";
    
    
    uint32_t copy_count = 0;
    for(uint32_t i = 0; i < dat2_sz; i++) if(0 == sm_dat2[i]) copy_count++;
    std::cout << "Copy:(" << copy_count << ")" << "\n";
    for(uint32_t i = 0; i < dat2_sz; i++) if(0 == sm_dat2[i]) {
        printf("%02hhx", dat_out[i] = dat2[i]);
    }
    std::cout << "\n";
    std::cout << "Copy chars:(" << copy_count << ")" << "\n";
    for(uint32_t i = 0; i < dat2_sz; i++) if(0 == sm_dat2[i]) printf("%c", dat2[i]);
    std::cout << "\n";
    
    if(dat2_sz != fwrite(&dat_out[0], sizeof(uint8_t), dat2_sz, file_out)) {
        std::cerr << "Write error. (" << out_file_name << ").\n";
        return -1;
    }
    
    fcloseall();
    
    return 0;
}


