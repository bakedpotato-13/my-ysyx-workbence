#include "Vtop.h"
#include "verilated.h"
#include "verilated_fst_c.h"
#include <fstream>
#include <cassert>
#include <iostream>
#include <string>
#include <cstdint>
#include <sys/time.h>

// uint64_t get_time_ms() {
//     struct timeval tv;
//     gettimeofday(&tv, NULL);
//     //return (uint64_t)tv.tv_sec * 1000 + tv.tv_usec / 1000;
//     return (uint64_t)tv.tv_sec * 1000000 + tv.tv_usec;
// }

static uint64_t simu_boot_time = 0;

uint64_t sys_now_us() {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (uint64_t)tv.tv_sec * 1000000 + tv.tv_usec;
}

uint64_t get_time_us() {
    if (simu_boot_time == 0) simu_boot_time = sys_now_us();
    return sys_now_us() - simu_boot_time;
}

#define UART_ADDR       0x10000000
#define RTC_ADDR        0xa00003f8
#define RTC_ADDR_H      0xa00003fc

#define ROM_BASE        0x80000000        //接入AM
#define ROM_ADDR_WIDTH  20   //这些内存目前足够了
#define ROM_SIZE        (1 << ROM_ADDR_WIDTH)
#define ROM_WORDS       (ROM_SIZE / 4)    // 1M字节ROM

#define RAM_BASE        0x80000000      //接入AM
#define RAM_ADDR_WIDTH  24
#define RAM_SIZE        (1 << RAM_ADDR_WIDTH)
#define RAM_WORDS       (RAM_SIZE / 4)    // 16M字节RAM
//#define RAM_BASE        0x00000000        // C模拟器RAM从0地址起 测试sum mem

// ROM只读
uint32_t pmem[ROM_WORDS];         // 即ROM空间
// RAM可读写
uint8_t ram[RAM_SIZE];            // 字节寻址

// extern "C" int rom_read(int addr) {       //C模拟器仿真测mem sum
//     // addr为字节，pmem为word（4字节对齐）
//     uint32_t idx = ((uint32_t)addr ) / 4;
//     if (idx >= ROM_WORDS) {
//         printf("[ROM] Read OOB: 0x%08x\n", addr);
//         return 0;
//     }
//     return pmem[idx];
// }

extern "C" int pc_read(int addr) { //接入AM
    if ((uint32_t)addr < ROM_BASE || (uint32_t)addr >= ROM_BASE + ROM_SIZE) {
        printf("[ROM] Read OOB: 0x%08x\n", addr);
        return 0;
    }
    uint32_t idx = ((uint32_t)addr - ROM_BASE) / 4;
    if (idx >= ROM_WORDS) {
        printf("[ROM] Read OOB: 0x%08x\n", addr);
        return 0;
    }
    return pmem[idx];
}

// -------- RAM 读接口 --------
extern "C" int pmem_read(int addr) {
    //printf("\n");
    //printf("data=0x%0x\n", ram[addr]);

    if ((uint32_t)addr == UART_ADDR)   //简单实现
        return 0;

    // if((uint32_t)addr == RTC_ADDR) {  // 时钟MMIO
    //     return get_time_ms();
    // }
    uint64_t us = get_time_us();
    if (addr == RTC_ADDR) return (uint32_t)(us & 0xffffffff);
    if (addr == RTC_ADDR_H) return (uint32_t)(us >> 32) & 0xffffffff;

    uint32_t idx = uint32_t(addr);
    if (idx < RAM_BASE) {                                    //接入AM
        printf("[RAM] addr OOB (underflow): 0x%08x\n", addr);
        return 0;     //后面debug感觉要传一些别的参数
    }
    idx = idx - RAM_BASE;
    // 低地址判断
    //printf("data=0x%0x\n", ram[idx]);
    if (idx + 3 >= RAM_SIZE) {
        printf("[RAM] Read OOB: 0x%08x\n", addr);
        return 0;
    }
    // 拼成32位小端word
    // uint32_t data = 0;
    // for (int i = 0; i < 4; i++) {
    //     data |= ((uint32_t)ram[idx + i]) << (8 * i);
    // }
    uint32_t data = 0;
    data |= ((uint32_t)ram[idx + 0]) << 0;
    data |= ((uint32_t)ram[idx + 1]) << 8;
    data |= ((uint32_t)ram[idx + 2]) << 16;
    data |= ((uint32_t)ram[idx + 3]) << 24;
    //printf("[C RAM READ] addr=0x%x data=0x%x\n", idx, data);
    return data;
}

// -------- RAM 写接口 --------
extern "C" void pmem_write(int addr, int data, char wmask) {
    //printf("[C RAM WRITE] addr=0x%x data=0x%x wmask=0x%x\n", addr, data, wmask);
    if(addr == UART_ADDR) { putchar(data & 0xff); fflush(stdout); return; }   //尝试串口实现
    uint32_t idx = uint32_t(addr);

     if ((uint32_t)addr == UART_ADDR) {
        putchar(data & 0xff);   // 串口输出，低8位
        return;
    }

    if (idx < RAM_BASE) {
        printf("[RAM] addr OOB (underflow): 0x%08x\n", addr); //接入AM
        return;
    }
    idx = idx - RAM_BASE;
    //printf("[C RAM WRITE] addr=0x%x data=0x%x wmask=0x%x\n", idx, data, wmask);
    // OOB预警
    if (idx + 3 >= RAM_SIZE) {
        printf("[RAM] Write OOB: 0x%08x\n", addr);
        return;
    }
    //printf("old ram[%d]= 0x%08x\n", idx, ram[idx]);
    for (int i = 0; i < 4; i++) {
        if (wmask & (1 << i)) {
            ram[idx + i] = (data >> (8 * i)) & 0xff;
        }
    }
    //printf("new ram[%d]= 0x%08x\n", idx, ram[idx]);
}
// extern "C" int pmem_read(int raddr) {
//     // uint32_t data = 0;
//     // for (int i = 0; i < 4; i++) {
//     //     data |= ram[(raddr & ~0x3u) + i] << (8*i); //低两位清零对齐4字节
//     // }
//     // return data;
//     // 指令ROM区
//     if ((uint32_t)raddr >= ROM_BASE && (uint32_t)raddr < ROM_BASE + ROM_SIZE) {
//         uint32_t idx = ((uint32_t)raddr - ROM_BASE) >> 2;
//         return pmem[idx];
//     }
//     // 数据RAM区
//     if ((uint32_t)raddr >= RAM_BASE && (uint32_t)raddr < RAM_BASE + RAM_SIZE) {
//         uint32_t data = 0;
//         uint32_t base = (uint32_t)raddr - RAM_BASE;
//         for (int i = 0; i < 4; i++)
//             data |= ram[(base & ~0x3u) + i] << (8*i);
//         return data;
//     }
//     // 非法访问
//     printf("[WARN] pmem_read illegal addr: 0x%08x\n", raddr);
//     return 0;
// }

// extern "C" void pmem_write(int waddr, int wdata, char wmask) {
//     // for (int i = 0; i < 4; i++) {
//     //     if (wmask & (1 << i)) {
//     //         ram[(waddr & ~0x3u) + i] = (wdata >> (8*i)) & 0xff;
//     //     }
//     // }
//     // 只允许写RAM区，不允许写ROM
//     if ((uint32_t)waddr >= RAM_BASE && (uint32_t)waddr < RAM_BASE + RAM_SIZE) {
//         uint32_t base = (uint32_t)waddr - RAM_BASE;
//         for (int i = 0; i < 4; i++) {
//             if (wmask & (1 << i)) {
//                 ram[(base & ~0x3u) + i] = (wdata >> (8*i)) & 0xff;
//             }
//         }
//         return;
//     }
//     // 尝试写ROM给警告
//     if ((uint32_t)waddr >= ROM_BASE && (uint32_t)waddr < ROM_BASE + ROM_SIZE) {
//         printf("[WARN] pmem_write attempt to write ROM: 0x%08x\n", waddr);
//         return;
//     }
//     printf("[WARN] pmem_write illegal addr: 0x%08x\n", waddr);
// }


bool npc_trap_finish = false;
extern "C" void npc_trap() {
    // puts("ebreak, simulation finished");
    npc_trap_finish = true;
}

// 支持文本和bin两种ROM加载
// void load_hex(const char* filename) {
//     std::ifstream fin(filename);
//     assert(fin && "[error] .hex open fail!");
//     std::string line;
//     int addr = 0;
//     while (std::getline(fin, line)) {
//         // 跳过空白和全是注释的行
//         if (line.empty() || line.find_first_not_of(" \t\n\r") == std::string::npos)
//             continue;
//         // 跳过以#或//开头的注释行（如果你的hex文件里有）
//         if (line[0] == '#' || (line[0] == '/' && line[1] == '/'))
//             continue;
//         try {
//             pmem[addr++] = std::stoul(line, nullptr, 16);
//         } catch (std::invalid_argument& e) {
//             printf("[Error] Invalid line in HEX file: '%s'\n", line.c_str());
//             continue;
//         }
//     }
//     fin.close();
// }


void load_hex(const char* filename) {
    std::ifstream fin(filename);
    assert(fin && "[error] mem.hex open fail!");
    std::string line;
    while (std::getline(fin, line)) {
        if (line.empty() || !isxdigit(line[0]))
            continue;
        size_t colon = line.find(':');
        if (colon == std::string::npos) continue;
        // 行首是word地址，乘4变字节
        uint32_t base_word_addr = std::stoul(line.substr(0, colon), nullptr, 16);
        uint32_t base_addr = base_word_addr * 4; 
        size_t pos = colon + 1;
        int idxw = 0;
        while (pos < line.size()) {
            while (pos < line.size() && isspace(line[pos])) pos++;
            if (pos >= line.size()) break;
            size_t next = line.find(' ', pos);
            std::string word = (next == std::string::npos) ? line.substr(pos) : line.substr(pos, next - pos);
            if (word.empty()) break;
            uint32_t val = std::stoul(word, nullptr, 16);

            // --- 同时写ROM/RAM ---
            int pmem_idx = (base_addr + idxw * 4) / 4;
            if (pmem_idx >= 0 && pmem_idx < ROM_WORDS)
                pmem[pmem_idx] = val;

            int ram_addr = base_addr + idxw * 4;
            if (ram_addr >= 0 && ram_addr + 3 < RAM_SIZE) {
                ram[ram_addr + 0] = (val >> 0) & 0xff;
                ram[ram_addr + 1] = (val >> 8) & 0xff;
                ram[ram_addr + 2] = (val >> 16) & 0xff;
                ram[ram_addr + 3] = (val >> 24) & 0xff;
            }
            idxw++;
            if (next == std::string::npos) break;
            pos = next + 1;
        }
    }
    fin.close();
}

// void load_bin(const char* filename) {
//     std::ifstream fin(filename, std::ios::binary);
//     assert(fin && "[error] rom.bin open fail!");
//     fin.read((char*)pmem, ROM_WORDS * 4);
//     fin.close();
// }

void load_bin(const char* filename) {
    std::ifstream fin(filename, std::ios::binary);
    assert(fin && "[error] rom.bin open fail!");
    fin.seekg(0, std::ios::end);
    size_t file_size = fin.tellg();
    fin.seekg(0, std::ios::beg);

    if (file_size > ROM_SIZE) file_size = ROM_SIZE;
    fin.read((char*)pmem, file_size);
    size_t write_size = (file_size > RAM_SIZE) ? RAM_SIZE : file_size;
    for (size_t i = 0; i < write_size; ++i) {
        ram[i] = ((uint8_t*)pmem)[i];
    }
    fin.close();
}

void load_mem(const char* filename) {
    std::ifstream fin(filename);
    assert(fin && "[error] rom.mem open fail!");
    std::string line;
    int addr = 0;
    while (std::getline(fin, line)) {
        if (line.empty()) continue;
        pmem[addr++] = std::stoul(line, nullptr, 16);
    }
    fin.close();
}

int main(int argc, char** argv) {
    Verilated::traceEverOn(true);

    Vtop* top = new Vtop;

    VerilatedFstC* tfp = new VerilatedFstC;
    top->trace(tfp, 99);         // trace深度可调
    tfp->open("wave.fst"); //开启波形

    for (int i = 0; i < ROM_WORDS; ++i) pmem[i] = 0;
    for (int i = 0; i < RAM_SIZE; ++i) ram[i] = 0;

    //load_mem("minirv/source/rom.mem"); // 或者load_mem
    //load_hex("minirv/source/mem.hex");
    const char *binpath = (argc > 1) ? argv[1] : "minirv/source/test.bin"; //接入AM
    load_bin(binpath);
    // for (int i = 0; i < 10; ++i)
    //    printf("pmem[%d]=0x%08x\n", i, pmem[i]);

    top->reset = 1;
    //top->inst = pmem[0];
    for (int i = 0; i < 10; ++i) { // 复位几个周期
        top->clk = 0; top->eval();
        tfp->dump(i*2);             // 每零拍也可以dump波形
        top->clk = 1; top->eval();
        tfp->dump(i*2+1);
    }
    top->reset = 0;

    // top->rom_data = pmem[0];
    // top->clk = 0; top->eval(); tfp->dump(100);
    // top->clk = 1; top->eval(); tfp->dump(101);

    // 仿真主循环
    // for (int cycle = 0; cycle < 100; ++cycle) {
    //     // 喂ROM指令
    //     // top->rom_data = pmem[top->pc / 4];

    //     if (npc_trap_finish) break;
    //     // 拉时钟前
    //     top->clk = 0; top->eval();
    //     tfp->dump(102+cycle * 2); // dump下降沿波形
    //     // 拉时钟后
    //     top->clk = 1; top->eval();

    //     tfp->dump(102+cycle * 2 + 1); // dump上升沿波形
    //     //top->inst = pmem[top->pc / 4];
    //     // 可以添加更多监控
    //     printf("cycle=%d, pc=0x%08x, a0=0x%08x\n",
    //         cycle, top->pc, top->reg_a0);

    //     if (Verilated::gotFinish()) break;
    //     // 也可加断点: if(top->pc == 某地址) break;
    // }

    int cycle = 0;
    while(1) {
        //printf("pc=0x%08x, inst=0x%08x, a0=0x%08x\n", top->pc, top->debug_inst, top->reg_a0);
        if (npc_trap_finish) {
            //puts("ebreak, simulation finished");
            break;
        }
        top->clk = 0; top->eval();
        tfp->dump(102+cycle * 2); // dump下降沿波形
        top->clk = 1; top->eval();
        tfp->dump(102+cycle * 2 + 1); // dump上升沿波形
        //printf("pc=0x%08x, a0=0x%08x\n", top->pc, top->reg_a0);
        if (Verilated::gotFinish()) break;
        cycle++;
        // if(cycle > 10000) break; //防止一直循环
    }
    if(npc_trap_finish) {
        if (top->reg_a0 == 0) {
        std::cout << "\033[1;32mHIT GOOD TRAP\033[0m at pc = 0x" << std::hex << top->pc << std::endl;
        } else {
        std::cout << "\033[1;31mHIT BAD TRAP\033[0m at pc = 0x" << std::hex << top->pc 
                  << ", code = 0x" << top->reg_a0 << std::endl;
        }
    }
    tfp->close();
    std::cout << "final: a0 = 0x" << std::hex << top->reg_a0 << std::endl;
    std::cout << "total cycles = " << cycle << std::endl;
    delete top;
    return 0;
}
