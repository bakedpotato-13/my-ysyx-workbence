module EXU(
  input  [31:0] src1,
  input  [31:0] src2,
  input  [31:0] imm,
  input  [31:0] offset,
  input  [2:0]  funct3,
  input  [6:0]  opcode,
  input  [31:0] ram_rdata,
  output reg [31:0] ram_addr,
  output reg [31:0] alu_out
);

always @(*) begin
  case (opcode) 
   7'b0110011: alu_out = src1 + src2;  // add
   7'b0010011: alu_out = src1 + imm;   // addi
   7'b0110111: alu_out = imm;          // lui
   7'b0000011: begin
    ram_addr = src1 + offset;
    case(funct3)
     3'b100: alu_out = {24'b0, ram_rdata[7:0]};  //lbu
     3'b010: alu_out = ram_rdata[31:0]; //lw
     default: alu_out = 32'b0;
   endcase
   end
   7'b0100011: begin
    ram_addr = src1 + offset;
    case(funct3) 
     3'b000: alu_out = {24'b0, src2[7:0]}; //sb
     3'b010: alu_out = src2[31:0]; //sw
     default: alu_out = 32'b0;
   endcase
   end
   7'b1100111: alu_out = (src1 + offset) & ~1; //jalr
   default: begin 
    alu_out = 32'b0;
    ram_addr = 32'b0;
   end
  endcase
end

endmodule