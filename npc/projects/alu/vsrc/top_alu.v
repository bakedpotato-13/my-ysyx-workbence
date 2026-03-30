//其实设计的不太好
module top_alu #(
  parameter integer UNUSED = 0
)(
  input  wire        clk,
  input  wire        rst,

  // raw button inputs from board
  input  wire        btn_f0,
  input  wire        btn_f1,
  input  wire        btn_f2,
  input  wire        btn_confirm,

  // ALU inputs (directly wired to switches on board)
  input  wire [3:0]  A,
  input  wire [3:0]  B,

  // ALU/display outputs
  output reg  [3:0]  out,
  output reg         zero,
  output reg         overflow,
  output reg         carry,
  output reg  [7:0]  led,

  // seven segment outputs (each active-low, bit0=a ... bit6=g)
  output reg  [6:0]  seg0,
  output reg  [6:0]  seg1,
  output reg  [6:0]  seg2,
  output reg  [6:0]  seg3,
  output reg  [6:0]  seg4,
  output reg  [6:0]  seg5,
  output reg  [6:0]  seg6,
  output reg  [6:0]  seg7,

  // synchronized button outputs (1 = pressed after sync) — useful for C++ debug
  output wire        btn_f0_db,
  output wire        btn_f1_db,
  output wire        btn_f2_db,
  output wire        btn_confirm_db,

  // UI state & committed func visible to C++
  output reg  [1:0]  ui_state,   // 0=select func,1=show A/B,2=show result
  output reg  [2:0]  func_out,   // committed func (valid after first confirm)

  // preview export so C++ can show current preview bits before commit
  output reg  [2:0]  preview_func_out
);

  // ------------------------
  // simple synchronizers + edge detect for four buttons
  // ------------------------
  reg sync_f0_0, sync_f0_1, prev_sync_f0;
  reg sync_f1_0, sync_f1_1, prev_sync_f1;
  reg sync_f2_0, sync_f2_1, prev_sync_f2;
  reg sync_cf_0,  sync_cf_1,  prev_sync_cf;

  // assign synchronized values to outputs for debug
  assign btn_f0_db = sync_f0_1;
  assign btn_f1_db = sync_f1_1;
  assign btn_f2_db = sync_f2_1;
  assign btn_confirm_db = sync_cf_1;

  // ------------------------
  // UI FSM (internal) using rising-edge on sync_*_1 to latch preview or advance
  // ------------------------
  reg [2:0] preview_func;   //当前按钮的选择
  reg [2:0] func_reg;       //确认功能的选择

  // ALU / display temporaries
  wire signed [4:0] A_s = {A[3], A};
  wire signed [4:0] B_s = {B[3], B};
  wire [4:0] sum_u  = {1'b0, A} + {1'b0, B};
  wire [4:0] diff_u = {1'b0, A} - {1'b0, B};
  wire signed [4:0] sum_s  = A_s + B_s;
  wire signed [4:0] diff_s = A_s - B_s;

  reg [3:0] alu_out;
  reg alu_zero, alu_overflow, alu_carry;

  integer i;
  reg [4:0] absA; reg signA;
  reg [3:0] tensA, onesA;
  reg [4:0] absB; reg signB;
  reg [3:0] tensB, onesB;
  reg [4:0] absR; reg signR;
  reg [3:0] tensR, onesR;
  reg signed [4:0] res_s;
  reg [4:0] tmp_val;

  always @(posedge clk or posedge rst) begin
    if (rst) begin
      // synchronizers init
      sync_f0_0 <= 1'b0; sync_f0_1 <= 1'b0; prev_sync_f0 <= 1'b0;
      sync_f1_0 <= 1'b0; sync_f1_1 <= 1'b0; prev_sync_f1 <= 1'b0;
      sync_f2_0 <= 1'b0; sync_f2_1 <= 1'b0; prev_sync_f2 <= 1'b0;
      sync_cf_0  <= 1'b0; sync_cf_1  <= 1'b0; prev_sync_cf  <= 1'b0;

      // ui
      preview_func <= 3'b000;
      func_reg <= 3'b000;
      ui_state <= 2'd0;
      func_out <= 3'b000;
      preview_func_out <= 3'b000;

      // ALU outputs
      out <= 4'h0; zero <= 1'b1; overflow <= 1'b0; carry <= 1'b0;
      led <= 8'h00;
    end else begin
      // two-stage synchronizers
      sync_f0_0 <= btn_f0; sync_f0_1 <= sync_f0_0;
      sync_f1_0 <= btn_f1; sync_f1_1 <= sync_f1_0;
      sync_f2_0 <= btn_f2; sync_f2_1 <= sync_f2_0;
      sync_cf_0  <= btn_confirm; sync_cf_1  <= sync_cf_0;

      //检测rising edge 只有这一拍变化才有效
      if ((sync_f0_1) && (!prev_sync_f0)) begin
        if (ui_state == 2'd0) preview_func[0] <= ~preview_func[0]; //只在选择状态下切换
      end
      if ((sync_f1_1) && (!prev_sync_f1)) begin
        if (ui_state == 2'd0) preview_func[1] <= ~preview_func[1];
      end
      if ((sync_f2_1) && (!prev_sync_f2)) begin
        if (ui_state == 2'd0) preview_func[2] <= ~preview_func[2];
      end

      // confirm rising edge advances FSM
      if ((sync_cf_1) && (!prev_sync_cf)) begin
        if (ui_state == 2'd0) begin
          // commit preview -> func_reg, go show A/B
          func_reg <= preview_func;
          ui_state <= 2'd1;
        end else if (ui_state == 2'd1) begin
          // compute and show result
          ui_state <= 2'd2;
        end else begin
          // ui_state == 2 : restart selection
          ui_state <= 2'd0;
          preview_func <= 3'b000;
          func_reg <= 3'b000;
        end
      end

      // update previous syncs for edge detection next cycle
      prev_sync_f0 <= sync_f0_1;
      prev_sync_f1 <= sync_f1_1;
      prev_sync_f2 <= sync_f2_1;
      prev_sync_cf <= sync_cf_1;

      // 在main里显示看是否符合预期
      func_out <= func_reg;
      preview_func_out <= preview_func;
    end
  end

  //ALU combinational
  always @(*) begin
    case (func_reg)
      3'b000: begin alu_out = sum_u[3:0]; alu_carry = sum_u[4]; alu_overflow = (A[3]&B[3]&~sum_s[3])|(~A[3]&~B[3]&sum_s[3]); end    //加法
      3'b001: begin alu_out = diff_u[3:0]; alu_carry = ~diff_u[4]; alu_overflow = (A[3]&~B[3]&~diff_s[3])|(~A[3]&B[3]&diff_s[3]); end //减法
      3'b010: begin alu_out = (~A) & 4'hF; alu_carry = 1'b0; alu_overflow = 1'b0; end      //取反
      3'b011: begin alu_out = A & B; alu_carry = 1'b0; alu_overflow = 1'b0; end            //与
      3'b100: begin alu_out = A | B; alu_carry = 1'b0; alu_overflow = 1'b0; end            //或
      3'b101: begin alu_out = A ^ B; alu_carry = 1'b0; alu_overflow = 1'b0; end            //异或
      3'b110: begin alu_out = (A_s < B_s) ? 4'h1 : 4'h0; alu_carry=1'b0; alu_overflow=1'b0; end      //比较大小
      3'b111: begin alu_out = (A == B) ? 4'h1 : 4'h0; alu_carry=1'b0; alu_overflow=1'b0; end         //判断相等
      default: begin alu_out = 4'h0; alu_carry=1'b0; alu_overflow=1'b0; end
    endcase
    alu_zero = (alu_out == 4'h0);
  end

  // register ALU outputs
  always @(posedge clk or posedge rst) begin
    if (rst) begin
      out <= 4'h0; zero <= 1'b1; overflow <= 1'b0; carry <= 1'b0;
    end else begin
      out <= alu_out; zero <= alu_zero; overflow <= alu_overflow; carry <= alu_carry;
    end
  end

  // LED mapping
  always @(posedge clk or posedge rst) begin
    if (rst) led <= 8'h00;
    else begin
      led[3:0] <= out; led[4] <= zero; led[5] <= carry; led[6] <= overflow; led[7] <= 1'b0;
    end
  end

  // 7-seg encoding (active-low)
  function [6:0] seg7code_al_low;
    input [4:0] code;
    reg [6:0] high;
    begin
      case (code)
        5'd0:  high = 7'b1111110;
        5'd1:  high = 7'b0110000;
        5'd2:  high = 7'b1101101;
        5'd3:  high = 7'b1111001;
        5'd4:  high = 7'b0110011;
        5'd5:  high = 7'b1011011;
        5'd6:  high = 7'b1011111;
        5'd7:  high = 7'b1110000;
        5'd8:  high = 7'b1111111;
        5'd9:  high = 7'b1110011;
        5'd10: high = 7'b1110111;
        5'd11: high = 7'b0001111;
        5'd12: high = 7'b1001110;
        5'd13: high = 7'b0111101;
        5'd14: high = 7'b1101111;
        5'd15: high = 7'b1000111;
        5'd16: high = 7'b0000001; // '-'
        default: high = 7'b0000000; // blank
      endcase
      seg7code_al_low = ~high;
    end
  endfunction

  // Build display_nibbles according to ui_state
  reg [4:0] display_nibbles [7:0];

  always @(*) begin
    // default blank
    for (i = 0; i < 8; i = i + 1) display_nibbles[i] = 5'd17;

    // compute tens/ones for A,B,result using small arithmetic (0..16 ranges)
    if (A_s < 0) begin signA = 1; absA = -A_s; end else begin signA = 0; absA = A_s; end
    tensA = (absA >= 5'd10) ? 4'd1 : 4'd0; tmp_val = (absA >= 5'd10) ? (absA - 5'd10) : absA; onesA = tmp_val[3:0];
    if (B_s < 0) begin signB = 1; absB = -B_s; end else begin signB = 0; absB = B_s; end
    tensB = (absB >= 5'd10) ? 4'd1 : 4'd0; tmp_val = (absB >= 5'd10) ? (absB - 5'd10) : absB; onesB = tmp_val[3:0];

    case (func_reg)
      3'b000: res_s = sum_s;
      3'b001: res_s = diff_s;
      default: res_s = {alu_out[3], alu_out};
    endcase
    if (res_s < 0) begin signR = 1; absR = -res_s; end else begin signR = 0; absR = res_s; end
    tensR = (absR >= 5'd10) ? 4'd1 : 4'd0; tmp_val = (absR >= 5'd10) ? (absR - 5'd10) : absR; onesR = tmp_val[3:0];

    // selection page: preview bits shown on seg2/seg1/seg0
    if (ui_state == 2'd0) begin
      display_nibbles[2] = preview_func[2] ? 5'd1 : 5'd0;
      display_nibbles[1] = preview_func[1] ? 5'd1 : 5'd0;
      display_nibbles[0] = preview_func[0] ? 5'd1 : 5'd0;
    end else if (ui_state == 2'd1) begin
      // show A (7..6) and B (5..4)
      display_nibbles[7] = signA ? 5'd16 : ((tensA != 0) ? {1'b0, tensA} : 5'd17);
      display_nibbles[6] = {1'b0, onesA};
      display_nibbles[5] = signB ? 5'd16 : ((tensB != 0) ? {1'b0, tensB} : 5'd17);
      display_nibbles[4] = {1'b0, onesB};
      display_nibbles[3] = 5'd17; display_nibbles[2] = 5'd17;
    end else if (ui_state == 2'd2) begin
      display_nibbles[7] = signR ? 5'd16 : ((tensR != 0) ? {1'b0, tensR} : 5'd17);
      display_nibbles[6] = {1'b0, onesR};
      display_nibbles[5] = 5'd17; display_nibbles[4] = 5'd17;
    end else begin
      // fallback
      display_nibbles[7] = {1'b0, A}; display_nibbles[6] = {1'b0, B};
      display_nibbles[5] = func_reg[2] ? 5'd1 : 5'd0;
      display_nibbles[4] = func_reg[1] ? 5'd1 : 5'd0;
      display_nibbles[3] = func_reg[0] ? 5'd1 : 5'd0;
      display_nibbles[2] = {1'b0, out};
      display_nibbles[1] = 5'd17; display_nibbles[0] = 5'd17;
    end
  end

  // drive segments
  always @(*) begin
    seg0 = seg7code_al_low(display_nibbles[0]);
    seg1 = seg7code_al_low(display_nibbles[1]);
    seg2 = seg7code_al_low(display_nibbles[2]);
    seg3 = seg7code_al_low(display_nibbles[3]);
    seg4 = seg7code_al_low(display_nibbles[4]);
    seg5 = seg7code_al_low(display_nibbles[5]);
    seg6 = seg7code_al_low(display_nibbles[6]);
    seg7 = seg7code_al_low(display_nibbles[7]);
  end

endmodule