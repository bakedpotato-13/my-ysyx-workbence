// 顶层：同样做同步+去抖+寄存（用于内部逻辑），
// 但把 LED[2:0] 和 HEX0 直接驱动为组合优先编码器的即时结果(dout_comb)
// 这样 UI/LED 对拨码的反馈是即时的（零周期延迟），不会“差一拍”。
// LED[4] 仍显示已寄存/稳定(valid_reg)状态（可选）。
module top_priority_encoder (
    input  wire        clk,
    input  wire        rst,   // active-high reset
    input  wire [8:0]  SW,    // SW[7:0] data, SW[8] enable
    output wire [4:0]  LED,   // LED[2:0]=即时组合结果, LED[4]=寄存后的 valid
    output wire [6:0]  HEX0   // 7-seg segments
);

wire [7:0] raw_din = SW[7:0];
wire       raw_en  = SW[8];

// 同步+去抖模块产生稳定输入（用于内部寄存或后续逻辑）
wire [7:0] din_stable;
wire       en_stable;
switch_sync_debounce #(.NUM(8), .CLK_FREQ(50000000), .DB_MS(20)) u_deb (
    .clk(clk), .rst(rst), .in_async(raw_din), .out_sync(din_stable)
);
switch_sync_debounce #(.NUM(1), .CLK_FREQ(50000000), .DB_MS(20)) u_deb_en (
    .clk(clk), .rst(rst), .in_async({raw_en}), .out_sync({en_stable})
);

// 组合优先编码器（即时组合值）
wire [2:0] dout_comb;
wire       valid_comb;
priority_encoder_8_to_3 u_encoder_comb (
    .din(raw_din),   // NOTE: 使用 raw_din 以获得即时反馈
    .en(raw_en),
    .dout(dout_comb),
    .valid(valid_comb)
);

// 内部使用的组合结果也可以基于稳定值（din_stable/en_stable）
// 这里同时保留一个基于稳定输入的组合分支（可按需）
wire [2:0] dout_comb_stable;
wire       valid_comb_stable;
priority_encoder_8_to_3 u_encoder_stable (
    .din(din_stable),
    .en(en_stable),
    .dout(dout_comb_stable),
    .valid(valid_comb_stable)
);

// 寄存输出（同步寄存来自稳定输入的结果，模拟实际硬件）
reg [2:0] dout_reg;
reg       valid_reg;
always @(posedge clk or posedge rst) begin
    if (rst) begin
        dout_reg  <= 3'b000;
        valid_reg <= 1'b0;
    end else begin
        dout_reg  <= dout_comb_stable;
        valid_reg <= valid_comb_stable;
    end
end

// 显示：把 LED[2:0] 显示为即时组合结果（raw -> encoded），这样交互更灵敏
assign LED[2:0] = dout_comb;     // 即时显示（零周期）
assign LED[3]   = 1'b0;
assign LED[4]   = valid_reg;     // 显示寄存后的有效位（或者改为 valid_comb 依据需要）

// 7-seg 显示即时结果（或改用 dout_reg 显示寄存值）
wire [6:0] seg;
hex7seg u_hex (
    .value({1'd0,dout_comb}),
    .seg(seg)
);

// 若数码管极性为 common-cathode（active HIGH），请取反： assign HEX0 = ~seg;
assign HEX0 = seg;

endmodule