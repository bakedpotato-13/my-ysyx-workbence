import "DPI-C" function void npc_trap();

import "DPI-C" function int pmem_read(input int raddr);
import "DPI-C" function void pmem_write(input int waddr, input int wdata, input byte wmask);

// import "DPI-C" function int ram_read(input int raddr);
// import "DPI-C" function void ram_write(input int waddr, input int wdata, input byte wmask);
import "DPI-C" function int pc_read(input int raddr);

module top(
  input         clk,
  input         reset,
  // 外部仿真用ROM读口（可选）
  output reg [31:0] pc,
  // input  [31:0] rom_data,
  //input  [31:0] inst,
  // input  [31:0] ram_rdata, //no achieve
  // output [31:0] ram_addr,
  // output [31:0] ram_wdata,
  output        debug_ram_wen,
  // 可加更多信号，如仿真调试用
  output [31:0] reg_a0,
  output        debug_pc_flag, 
  output [31:0] debug_imm,
  output [31:0] debug_alu_out,
  output [31:0] debug_ram_rdata,
  output [31:0] debug_inst,
  output [31:0] debug_ram_addr,
  output [31:0] debug_offset
);

//可以先通过一个指令梳理一下该怎么写
wire [31:0] src1, src2, alu_out;
wire [4:0] rd, rs1, rs2;
wire [2:0] funct3;
wire [6:0] funct7, opcode;
wire [31:0] imm, offset;
wire gpr_wen, ram_wen_internal, pc_flag;
wire [31:0] gpr_wdata;
wire [31:0] ram_rdata, ram_addr, ram_wdata;

wire [31:0] next_pc = pc_flag ? alu_out : pc + 4;
reg [31:0] inst_reg;

//我是想到做F时的时候就是这样指向指令，然后跟着更新到新的pc指向的指令
always @(posedge clk) begin
  if (reset) begin
    pc       <= 32'h80000000;           //接入AM
    inst_reg <= pc_read(32'h80000000);

    // pc          <= 32'b0;
    // inst_reg    <= rom_read(0);
  end else begin
    pc       <= pc_flag ? alu_out : pc + 4;
    inst_reg <= pc_read(next_pc);
  end
end


assign debug_ram_wen = ram_wen_internal;
assign ram_wdata = alu_out;
assign debug_pc_flag = pc_flag;
assign debug_imm = imm;
assign debug_alu_out = alu_out;
assign debug_offset = offset;
assign debug_inst = inst_reg[31:0];
assign debug_ram_rdata = ram_rdata;
assign debug_ram_addr = ram_addr;


IDU idu (       
    .inst   (inst_reg),
    .opcode (opcode),
    .rd     (rd),
    .rs1    (rs1),
    .rs2    (rs2),
    .imm    (imm),
    .offset (offset),
    .funct3 (funct3),
    .gpr_wen (gpr_wen),
    .pc_flag (pc_flag),
    .ram_wen (ram_wen_internal),
    .funct7 (funct7)
);

LSU lsu (
    .clk      (clk),
    .opcode   (opcode),
    .funct3   (funct3),
    .ram_wen  (ram_wen_internal),
    .ram_addr (ram_addr),
    .ram_wdata(alu_out),
    .ram_rdata(ram_rdata)
);

WBU wbu (
    .pc_flag  (pc_flag),
    .pc       (pc),
    .wdata    (alu_out),
    .gpr_wdata(gpr_wdata)
);

// IFU ifu (               //取指模块 IFU的作用已经在sim_main.cpp那里完成了
//     .clk      (clk),
//     .reset    (reset),
//     .inst     (inst),
//     .pc       (pc),
//     .rom_data (rom_data)
// );

EXU exu (
    .alu_out  (alu_out),
    .src1     (src1),
    .src2     (src2),
    .imm      (imm),
    .opcode   (opcode),
    .offset   (offset),
    .ram_rdata (ram_rdata),
    .ram_addr (ram_addr),
    .funct3   (funct3)
);

RegisterFile #(.ADDR_WIDTH(5), .DATA_WIDTH(32)) gprfile ( //通用寄存器组
  .clk    (clk),
  .reset  (reset),
  .wdata  (gpr_wdata),
  .waddr  (rd),
  .wen    (gpr_wen),
  .raddr_a0 (5'd10),
  .rdata_a0 (reg_a0),
  .raddr1 (rs1),
  .raddr2 (rs2),
  .rdata1 (src1),
  .rdata2 (src2)
);

endmodule