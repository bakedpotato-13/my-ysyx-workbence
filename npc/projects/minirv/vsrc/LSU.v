module LSU(                  //这个模块相当于在外面
  // 和RAM打交互
  input        clk,
  input  [2:0] funct3,
  input  [6:0] opcode,
  input       ram_wen,
  input [31:0] ram_addr,
  input [31:0] ram_wdata,
  output reg [31:0] ram_rdata
);
  always @(*) begin
    // if(opcode == 7'b0000011 && !ram_wen) ram_rdata = ram_read(ram_addr);
    if(opcode == 7'b0000011 && !ram_wen) ram_rdata = pmem_read(ram_addr); //统一
    else ram_rdata = 32'b0;

  end

  always @(posedge clk) begin
      if(ram_wen) begin
        case(funct3)
        //  3'b000:ram_write(ram_addr, ram_wdata, 8'b00000001);
        //  3'b010:ram_write(ram_addr, ram_wdata, 8'b00001111);
        3'b000: pmem_write(ram_addr, ram_wdata, 8'b00000001);
        3'b010: pmem_write(ram_addr, ram_wdata, 8'b00001111);      //统一
         default: ;
        endcase
       end
  end

endmodule