import "DPI-C" function void npc_dpi_c_reg_export(input int id, input int value); //添加sdb

module RegisterFile #(ADDR_WIDTH = 1, DATA_WIDTH = 1) (
  input clk,
  input reset,
  input [DATA_WIDTH-1:0] wdata,
  input [ADDR_WIDTH-1:0] waddr,
  input [ADDR_WIDTH-1:0] raddr1,
  input [ADDR_WIDTH-1:0] raddr2,
  output [DATA_WIDTH-1:0] rdata1,
  output [DATA_WIDTH-1:0] rdata2,
  input [ADDR_WIDTH-1:0] raddr_a0,
  output [DATA_WIDTH-1:0] rdata_a0,
  input wen
);
  reg [DATA_WIDTH-1:0] rf [2**ADDR_WIDTH-1:0];
  
  // always @(posedge clk) begin                  //这里其实感觉需要初始化，但是他让我别改always里的内容所以先不加
  //   if (wen && (waddr != 0)) rf[waddr] <= wdata;
  //   rf[0] <= {DATA_WIDTH{1'b0}};
  // end

  always @(posedge clk) begin                  //尝试添加sdb
    if (reset) begin
      for (int i = 0; i < 2**ADDR_WIDTH; i++) begin
        rf[i] <= {DATA_WIDTH{1'b0}};
        npc_dpi_c_reg_export(i, 32'b0);
      end
    end else begin
      if (wen && (waddr != 0)) begin
       rf[waddr] <= wdata;
       npc_dpi_c_reg_export({27'b0,waddr}, wdata);
      end
    end
  end

  assign rdata1 = rf[raddr1];
  assign rdata2 = rf[raddr2];
  assign rdata_a0 = rf[raddr_a0];
endmodule