
// module top (
//   input  wire        clk,
//   input  wire        rst,
//   output wire [6:0]  seg0,
//   output wire [6:0]  seg1,
//   output wire [31:0] pc,
//   output wire        halt
// );

//   // parameters
//   localparam ROM_DEPTH = 1024;   // number of instructions that can be stored
//   localparam RAM_WORDS = 16384;  // number of 32-bit words in RAM (16384 words = 64KB)

//   // memories
//   reg [31:0] ROM [0:ROM_DEPTH-1];
//   reg [31:0] RAM [0:RAM_WORDS-1];

//   // register file and state
//   reg [31:0] regs [0:31];
//   reg [31:0] pc_reg;
//   reg        halt_reg;
//   reg [31:0] out_reg;

//   integer i;
//   // load ROM
//   initial begin
//     // put rom.mem in same directory; format: one 32-bit hex per line
//     $readmemh("scpu/source/rom.mem", ROM);
//   end

//   assign pc = pc_reg;
//   assign halt = halt_reg;

//   // 7-seg hex map (active-high a..g)
//   reg [6:0] seg0_r;
//   reg [6:0] seg1_r;
//   assign seg0 = ~seg0_r;
//   assign seg1 = ~seg1_r;

//   // reset/init
//   always @(posedge clk) begin
//     if (rst) begin
//       pc_reg <= 0;
//       halt_reg <= 0;
//       out_reg <= 0;
//       for (i = 0; i < 32; i = i + 1) regs[i] <= 32'b0;
//       for (i = 0; i < RAM_WORDS; i = i + 1) RAM[i] <= 32'b0;
//     end else begin
//       // main fetch-decode-execute (single-cycle style)
//       if (!halt_reg) begin
//         reg [31:0] inst;
//         reg [6:0] opcode;
//         reg [4:0] rd, rs1, rs2;
//         reg [2:0] funct3;
//         reg [6:0] funct7;
//         reg [11:0] imm12;
//         reg [31:0] imm12_sext;
//         reg [19:0] imm20;
//         reg [31:0] addr_word;
//         reg [31:0] load_word;
//         reg [31:0] store_word;
//         reg [1:0] byte_offset;
//         reg [7:0] byte_val;
//         reg [31:0] target_byte;
//         reg [31:0] target_idx;
//         reg [11:0] imm12_store;
//         reg [31:0] shifted;      // help variable for shifting load_word
//         integer shift_amount;    // integer used for variable shift

//         inst = ROM[pc_reg];
//         opcode = inst[6:0];

//         case (opcode)
//           // R-type (we implement ADD only)
//           7'h33: begin
//             rd = inst[11:7];
//             rs1 = inst[19:15];
//             rs2 = inst[24:20];
//             funct3 = inst[14:12];
//             funct7 = inst[31:25];
//             if (funct3 == 3'b000 && funct7 == 7'b0000000) begin
//               if (rd != 0) regs[rd] <= regs[rs1] + regs[rs2];
//             end
//             pc_reg <= pc_reg + 1;
//           end

//           // ADDI
//           7'h13: begin
//             rd = inst[11:7];
//             rs1 = inst[19:15];
//             imm12 = inst[31:20];
//             // sign-extend imm12
//             imm12_sext = { {20{imm12[11]}}, imm12 };
//             if (rd != 0) regs[rd] <= regs[rs1] + imm12_sext;
//             pc_reg <= pc_reg + 1;
//           end

//           // LUI
//           7'h37: begin
//             rd = inst[11:7];
//             imm20 = inst[31:12];
//             if (rd != 0) regs[rd] <= {imm20, 12'b0};
//             pc_reg <= pc_reg + 1;
//           end

//           // LOAD (lw, lbu)
//           7'h03: begin
//             rd = inst[11:7];
//             rs1 = inst[19:15];
//             funct3 = inst[14:12];
//             imm12 = inst[31:20];
//             imm12_sext = { {20{imm12[11]}}, imm12 };
//             addr_word = regs[rs1] + imm12_sext;
//             // word index and byte offset
//             if (funct3 == 3'b010) begin
//               // lw: check range
//               if ((addr_word >> 2) < RAM_WORDS) begin
//                 load_word = RAM[addr_word >> 2];
//               end else begin
//                 load_word = 32'b0;
//               end
//               if (rd != 0) regs[rd] <= load_word;
//               pc_reg <= pc_reg + 1;
//             end else if (funct3 == 3'b100) begin
//               // lbu
//               if ((addr_word >> 2) < RAM_WORDS) begin
//                 byte_offset = addr_word[1:0];
//                 load_word = RAM[addr_word >> 2];
//                 // avoid slicing an expression directly (Verilog syntax error)
//                 // compute shift amount in integer, shift into a reg, then slice
//                 shift_amount = byte_offset * 8;
//                 shifted = load_word >> shift_amount;
//                 byte_val = shifted[7:0];
//               end else begin
//                 byte_val = 8'b0;
//               end
//               if (rd != 0) regs[rd] <= {24'b0, byte_val};
//               pc_reg <= pc_reg + 1;
//             end else begin
//               // unsupported funct3 -> skip
//               pc_reg <= pc_reg + 1;
//             end
//           end

//           // STORE (sw, sb)
//           7'h23: begin
//             rs1 = inst[19:15];
//             rs2 = inst[24:20];
//             funct3 = inst[14:12];
//             imm12_store = {inst[31:25], inst[11:7]}; // S-type immediate
//             imm12_sext = { {20{imm12_store[11]}}, imm12_store };
//             addr_word = regs[rs1] + imm12_sext;
//             if (funct3 == 3'b010) begin
//               // sw: write whole word if in range
//               if ((addr_word >> 2) < RAM_WORDS) begin
//                 RAM[addr_word >> 2] <= regs[rs2];
//               end
//               pc_reg <= pc_reg + 1;
//             end else if (funct3 == 3'b000) begin
//               // sb: write byte within word
//               if ((addr_word >> 2) < RAM_WORDS) begin
//                 store_word = RAM[addr_word >> 2];
//                 byte_offset = addr_word[1:0];
//                 // expand the source byte to 32-bit before OR-ing to avoid width warnings
//                 case (byte_offset)
//                   2'b00: store_word = (store_word & 32'hFFFFFF00) | ({24'b0, regs[rs2][7:0]});
//                   2'b01: store_word = (store_word & 32'hFFFF00FF) | (({24'b0, regs[rs2][7:0]}) << 8);
//                   2'b10: store_word = (store_word & 32'hFF00FFFF) | (({24'b0, regs[rs2][7:0]}) << 16);
//                   2'b11: store_word = (store_word & 32'h00FFFFFF) | (({24'b0, regs[rs2][7:0]}) << 24);
//                 endcase
//                 RAM[addr_word >> 2] <= store_word;
//               end
//               pc_reg <= pc_reg + 1;
//             end else begin
//               pc_reg <= pc_reg + 1;
//             end
//           end

//           // JALR
//           7'h67: begin
//             rd = inst[11:7];
//             rs1 = inst[19:15];
//             imm12 = inst[31:20];
//             imm12_sext = { {20{imm12[11]}}, imm12 };
//             target_byte = regs[rs1] + imm12_sext;
//             // align by clearing LSB, convert to instruction index
//             target_idx = (target_byte & ~32'd1) >> 2;
//             if (rd != 0) regs[rd] <= (pc_reg << 2) + 4;
//             // If target_idx out of ROM range, clamp to 0 (or could set halt)
//             if (target_idx < ROM_DEPTH) pc_reg <= target_idx;
//             else pc_reg <= 0;
//           end

//           // SYSTEM (we treat EBREAK as halt)
//           7'h73: begin
//             // typical EBREAK encoding: imm[11:0] == 12'h001 (instruction 0x00100073)
//             if (inst[31:20] == 12'h001) begin
//               // EBREAK -> halt
//               halt_reg <= 1;
//             end else begin
//               // other system instructions: simply advance PC
//               pc_reg <= pc_reg + 1;
//             end
//           end

//           // CUSTOM OUT (I-type custom opcode 7'b0001011 = 0x0B)
//           7'b0001011: begin
//             // we use rs1 field as the source register
//             rs1 = inst[19:15];
//             out_reg <= regs[rs1];
//             pc_reg <= pc_reg + 1;
//           end

//           default: begin
//             // unknown opcode: advance PC to avoid lockup
//             pc_reg <= pc_reg + 1;
//           end
//         endcase
//       end // if !halt_reg
//     end // else rst
//   end // always

//   // 7-seg display update (no functions used)
//   always @(*) begin
//     reg [3:0] low_nib;
//     reg [3:0] high_nib;
//     low_nib  = out_reg[3:0];
//     high_nib = out_reg[7:4];

//     // seg0 (low nibble)
//     case (low_nib)
//       4'h0: seg0_r = 7'b1111110;
//       4'h1: seg0_r = 7'b0110000;
//       4'h2: seg0_r = 7'b1101101;
//       4'h3: seg0_r = 7'b1111001;
//       4'h4: seg0_r = 7'b0110011;
//       4'h5: seg0_r = 7'b1011011;
//       4'h6: seg0_r = 7'b1011111;
//       4'h7: seg0_r = 7'b1110000;
//       4'h8: seg0_r = 7'b1111111;
//       4'h9: seg0_r = 7'b1111011;
//       4'hA: seg0_r = 7'b1110111;
//       4'hB: seg0_r = 7'b0011111;
//       4'hC: seg0_r = 7'b1001110;
//       4'hD: seg0_r = 7'b0111101;
//       4'hE: seg0_r = 7'b1001111;
//       4'hF: seg0_r = 7'b1000111;
//       default: seg0_r = 7'b0000000;
//     endcase

//     // seg1 (high nibble)
//     case (high_nib)
//       4'h0: seg1_r = 7'b1111110;
//       4'h1: seg1_r = 7'b0110000;
//       4'h2: seg1_r = 7'b1101101;
//       4'h3: seg1_r = 7'b1111001;
//       4'h4: seg1_r = 7'b0110011;
//       4'h5: seg1_r = 7'b1011011;
//       4'h6: seg1_r = 7'b1011111;
//       4'h7: seg1_r = 7'b1110000;
//       4'h8: seg1_r = 7'b1111111;
//       4'h9: seg1_r = 7'b1111011;
//       4'hA: seg1_r = 7'b1110111;
//       4'hB: seg1_r = 7'b0011111;
//       4'hC: seg1_r = 7'b1001110;
//       4'hD: seg1_r = 7'b0111101;
//       4'hE: seg1_r = 7'b1001111;
//       4'hF: seg1_r = 7'b1000111;
//       default: seg1_r = 7'b0000000;
//     endcase
//   end

// endmodule


module top (
  input  wire        clk,
  input  wire        rst,
  output wire [6:0]  seg0,
  output wire [6:0]  seg1,
  output wire [31:0] pc,
  output wire        halt
);

  localparam ROM_DEPTH = 1024;
  localparam RAM_WORDS = 16384;

  reg [31:0] ROM [0:ROM_DEPTH-1];
  reg [31:0] RAM [0:RAM_WORDS-1];
  reg [31:0] regs [0:31];
  reg [31:0] pc_reg, next_pc;
  reg        halt_reg, next_halt;
  reg [31:0] out_reg, next_out;
  reg [6:0] seg0_r, seg1_r;
  integer i;

  // (1) Combinational decode/execute results
  reg [31:0] inst;
  reg [6:0]  opcode;
  reg [4:0]  rd, rs1, rs2;
  reg [2:0]  funct3;
  reg [6:0]  funct7;
  reg [11:0] imm12;
  reg [19:0] imm20;
  reg [11:0] imm12_store;
  reg [31:0] imm12_sext;
  reg [31:0] next_regs [0:31];

  wire [3:0] out_low = out_reg[3:0];
  wire [3:0] out_high = out_reg[7:4];

  initial begin
    $readmemh("scpu/source/rom.mem", ROM);
  end

  assign pc = pc_reg;
  assign halt = halt_reg;
  assign seg0 = ~seg0_r;
  assign seg1 = ~seg1_r;

  // 状态注册: 
  always @(posedge clk) begin
    if (rst) begin
      pc_reg   <= 0;
      halt_reg <= 0;
      out_reg  <= 0;
      for (i = 0; i < 32; i = i + 1) regs[i] <= 0;
      // RAM初始化略
    end else begin
      pc_reg   <= next_pc;
      halt_reg <= next_halt;
      out_reg  <= next_out;
      for (i = 0; i < 32; i = i + 1) regs[i] <= next_regs[i];
      // RAM写需做同理
    end
  end

  // 组合执行和下周期状态确定
  always @(*) begin
    // 缺省：不变
    for (i = 0; i < 32; i = i + 1) next_regs[i] = regs[i];
    next_pc = pc_reg;
    next_halt = halt_reg;
    next_out = out_reg;

    inst    = ROM[pc_reg];
    opcode  = inst[6:0];
    rd      = inst[11:7];
    rs1     = inst[19:15];
    rs2     = inst[24:20];
    funct3  = inst[14:12];
    funct7  = inst[31:25];
    imm12   = inst[31:20];
    imm20   = inst[31:12];
    imm12_store = {inst[31:25], inst[11:7]};
    imm12_sext  = (opcode == 7'h23) ? {{20{imm12_store[11]}}, imm12_store} : {{20{imm12[11]}}, imm12};

    case (opcode)
      7'h33: begin // add
        if (funct3 == 3'b000 && funct7 == 7'b0000000 && rd != 0)
          next_regs[rd] = regs[rs1] + regs[rs2];
        next_pc = pc_reg + 1;
      end
      7'h13: begin // addi
        if (rd != 0)
          next_regs[rd] = regs[rs1] + imm12_sext;
        next_pc = pc_reg + 1;
      end
      7'h37: begin // lui
        if (rd != 0)
          next_regs[rd] = {imm20, 12'b0};
        next_pc = pc_reg + 1;
      end
      7'h03: begin // load (忽略)
        next_pc = pc_reg + 1;
      end
      7'h23: begin // store (忽略)
        next_pc = pc_reg + 1;
      end
      7'h67: begin // jalr
        if (rd != 0)
          next_regs[rd] = (pc_reg << 2) + 4;
        next_pc = ((regs[rs1] + imm12_sext) & ~32'd1) >> 2;
      end
      7'h73: begin // ebreak = halt
        if (inst[31:20] == 12'h001)
          next_halt = 1;
        else
          next_pc = pc_reg + 1;
      end
      7'b0001011: begin // custom out
        next_out = regs[rs1];
        next_pc = pc_reg + 1;
      end
      default: begin
        next_pc = pc_reg + 1;
      end
    endcase
  end

  // 数码管
  always @(*) begin
    case (out_low)
      4'h0: seg0_r = 7'b1111110; 4'h1: seg0_r = 7'b0110000; 4'h2: seg0_r = 7'b1101101; 4'h3: seg0_r = 7'b1111001;
      4'h4: seg0_r = 7'b0110011; 4'h5: seg0_r = 7'b1011011; 4'h6: seg0_r = 7'b1011111; 4'h7: seg0_r = 7'b1110000;
      4'h8: seg0_r = 7'b1111111; 4'h9: seg0_r = 7'b1111011; 4'hA: seg0_r = 7'b1110111; 4'hB: seg0_r = 7'b0011111;
      4'hC: seg0_r = 7'b1001110; 4'hD: seg0_r = 7'b0111101; 4'hE: seg0_r = 7'b1001111; 4'hF: seg0_r = 7'b1000111;
    endcase
    case (out_high)
      4'h0: seg1_r = 7'b1111110; 4'h1: seg1_r = 7'b0110000; 4'h2: seg1_r = 7'b1101101; 4'h3: seg1_r = 7'b1111001;
      4'h4: seg1_r = 7'b0110011; 4'h5: seg1_r = 7'b1011011; 4'h6: seg1_r = 7'b1011111; 4'h7: seg1_r = 7'b1110000;
      4'h8: seg1_r = 7'b1111111; 4'h9: seg1_r = 7'b1111011; 4'hA: seg1_r = 7'b1110111; 4'hB: seg1_r = 7'b0011111;
      4'hC: seg1_r = 7'b1001110; 4'hD: seg1_r = 7'b0111101; 4'hE: seg1_r = 7'b1001111; 4'hF: seg1_r = 7'b1000111;
    endcase
  end

endmodule