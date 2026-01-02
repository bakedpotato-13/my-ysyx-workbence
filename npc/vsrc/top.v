module top(
    input clk,
    input rst,
    input sw0,
    input sw1,
    output reg led0
);

always @(posedge clk or posedge rst) begin
    if (rst)
        led0 <= 0;
    else
        led0 <= sw0 ^ sw1;
end

endmodule
