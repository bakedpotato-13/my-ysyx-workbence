module ps2_rx(
    input  wire        clk,
    input  wire        resetn,
    input  wire        ps2_clk,
    input  wire        ps2_data,
    output reg  [7:0]  data,
    output reg         data_valid
);
    reg [2:0] ps2_clk_sync;
    always @(posedge clk) ps2_clk_sync <= {ps2_clk_sync[1:0], ps2_clk}; //三拍同步寄存器
    wire sampling = ps2_clk_sync[2] & ~ps2_clk_sync[1]; // detect falling edge of ps2_clk PS/2协议下每个数据位总是发生在ps2_clk下降沿
                                                        //用前面的三拍子寄存器里的数据进行判断可以消除亚稳态和毛刺
    reg [9:0] buffer; // start + 8 data + parity + stop
    reg [3:0] count;

    always @(posedge clk) begin
        if (~resetn) begin
            count <= 4'd0;
            buffer <= 10'd0;
            data <= 8'h00;
            data_valid <= 1'b0;
        end else begin
            data_valid <= 1'b0;
            if (sampling) begin
                if (count == 4'd10) begin
                    // validate: start bit = 0, stop bit = 1, odd parity (^buffer[9:1] == 1)
                    if ((buffer[0] == 1'b0) && (ps2_data == 1'b1) && (^buffer[9:1] == 1'b1)) begin 
                        data <= buffer[8:1];
                        data_valid <= 1'b1;
                    end
                    count <= 4'd0;
                end else begin
                    buffer[count] <= ps2_data;
                    count <= count + 1'b1;
                end
            end
        end
    end
endmodule