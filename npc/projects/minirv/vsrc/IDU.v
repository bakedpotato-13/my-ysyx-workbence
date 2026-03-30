module IDU(
  input  [31:0] inst,
  output reg [6:0]  opcode,
  output reg [4:0]  rd,
  output reg [4:0]  rs1,
  output reg [4:0]  rs2,
  output reg [2:0]  funct3,
  output reg [6:0]  funct7,
  output reg [31:0] imm,
  output reg [31:0] offset,
  output reg        pc_flag,
  output reg        gpr_wen,
  output reg        ram_wen
  // 其它控制信号可按需求加
);

reg [31:0] imm12, imm20;
// assign opcode = inst[6:0];
// assign rd = inst[11:7];
// assign rs1 = inst[19:15];
// assign rs2 = inst[24:20];
// assign funct3 = inst[14:12];
// assign funct7 = inst[31:25];

// assign imm20 = {inst[31:12], 12'b0};           //我们只有32位所以这样写就好了
// assign imm12 = {{20{inst[31]}}, inst[31:20]};  // 立即数扩展

always @(*) begin
  opcode = 0;
  rd     = 0;
  rs1    = 0;
  rs2    = 0;
  funct3 = 0;
  funct7 = 0;
  imm    = 0;
  offset = 0;
  pc_flag = 0;
  gpr_wen = 0;

  opcode = inst[6:0];
  rd = inst[11:7];
  rs1 = inst[19:15];
  rs2 = inst[24:20];
  funct3 = inst[14:12];
  funct7 = inst[31:25];
  imm12 = {{20{inst[31]}}, inst[31:20]};
  imm20 = {inst[31:12], 12'b0};

  case(opcode)
    7'b0000011: begin
      offset = imm12;  //lbu lw
      gpr_wen = 1;
      imm = 0;
      pc_flag = 0;
      ram_wen = 0;
    end

    7'b0100011: begin
      offset = {{20{inst[31]}},inst[31:25], inst[11:7]}; //sb sw
      ram_wen = 1;
      imm = 0;
      pc_flag = 0;
      gpr_wen = 0;
    end
    7'b1100111: begin   //jalr
      offset = imm12;  
      gpr_wen = 1;
      pc_flag = 1;
      imm = 0;
      ram_wen = 0;
    end
    7'b0110111: begin  //lui
      imm = imm20;     
      gpr_wen = 1;
      offset = 0;
      ram_wen = 0;
      pc_flag = 0;
    end
    7'b0010011: begin
      imm = imm12;     //addi
      gpr_wen = 1;
      offset = 0;
      ram_wen = 0;
      pc_flag = 0;
    end
    7'b0110011: begin //add
      imm = 0;
      offset = 0;
      pc_flag = 0;
      ram_wen = 0;
      gpr_wen = 1; 
    end

    7'b1110011: begin  //ebreak
      imm = 32'b0;
      offset = 32'b0;
      pc_flag = 0;
      gpr_wen = 0;
      ram_wen = 0;
      if (inst == 32'b000000000001_00000_000_00000_1110011) npc_trap();
    end

    default: begin
      imm = 32'b0;
      offset = 32'b0;
      pc_flag = 0;
      gpr_wen = 0;
      ram_wen = 0;
    end
  endcase
end
endmodule