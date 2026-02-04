module WBU(
  input         pc_flag,
  input [31:0] wdata,
  input [31:0] pc,
  output reg [31:0] gpr_wdata
);

always @(*) begin
  gpr_wdata = pc_flag ? (pc + 4) : wdata;
end

endmodule