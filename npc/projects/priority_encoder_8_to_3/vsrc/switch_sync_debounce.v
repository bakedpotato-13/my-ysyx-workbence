// switch_sync_debounce.v
// 对多个异步开关进行两级同步 + 简单计数去抖（稳定一段时间后才更新输出）
// 参数化：NUM = 位数，CLK_FREQ（Hz），DB_MS（去抖时间，毫秒）
module switch_sync_debounce #(
    parameter integer NUM = 8,
    parameter integer CLK_FREQ = 50000000,
    parameter integer DB_MS = 20
)(
    input  wire                 clk,
    input  wire                 rst,   // active high
    input  wire [NUM-1:0]       in_async,
    output reg  [NUM-1:0]       out_sync   // 去抖并同步后的稳定输出
);

localparam integer THRESH = (CLK_FREQ/1000) * DB_MS; // 例如 50e6/1000*20 = 1,000,000

// two-stage synchronizer
reg [NUM-1:0] sync1;
reg [NUM-1:0] sync2;

// per-bit counters
reg [31:0] cnt [NUM-1:0];

integer i;
always @(posedge clk or posedge rst) begin
    if (rst) begin
        sync1 <= {NUM{1'b0}};
        sync2 <= {NUM{1'b0}};
        out_sync <= {NUM{1'b0}};
        for (i = 0; i < NUM; i = i + 1) cnt[i] <= 32'd0;
    end else begin
        // synchronizer
        sync1 <= in_async;
        sync2 <= sync1;
        // debounce logic per bit
        for (i = 0; i < NUM; i = i + 1) begin
            if (sync2[i] == out_sync[i]) begin
                cnt[i] <= 32'd0; // stable, reset counter
            end else begin
                if (cnt[i] >= THRESH) begin
                    out_sync[i] <= sync2[i];
                    cnt[i] <= 32'd0;
                end else begin
                    cnt[i] <= cnt[i] + 1;
                end
            end
        end
    end
end

endmodule