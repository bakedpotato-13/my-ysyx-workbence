
module keyboard_display_core(
    input  wire        clk,
    input  wire        rstn,
    input  wire        ps2_clk,
    input  wire        ps2_data,
    output reg  [6:0]  seg0,
    output reg  [6:0]  seg1,
    output reg  [6:0]  seg2,
    output reg  [6:0]  seg3,
    output reg  [6:0]  seg4,
    output reg  [6:0]  seg5,
    output reg  [6:0]  seg6,
    output reg  [6:0]  seg7,
    output reg [15:0]  press_count,
    output reg [7:0]   disp_ascii,
    output reg [7:0]   disp_scancode,
    output reg         key_down,
    output reg [7:0]   led
);

    reg [1:0] state;
    localparam IDLE = 2'd0, E0 = 2'd1, F0 = 2'd2, E0_F0 = 2'd3;

    reg key_held;
    reg [7:0] last_make_code;
    reg last_make_ext;

    wire [7:0] rx_byte;
    wire rx_valid;
    ps2_rx u_ps2_rx (
        .clk(clk),
        .resetn(rstn),
        .ps2_clk(ps2_clk),
        .ps2_data(ps2_data),
        .data(rx_byte),
        .data_valid(rx_valid)
    );

    // 显示译码组合逻辑
    reg [7:0] cnt8, tmp_cnt;
    reg [3:0] tens, ones;
    reg [6:0] s0, s1, s2, s3, s4, s5, s6, s7;
    always @* begin
        cnt8 = press_count[7:0] % 8'd100;
        tmp_cnt = cnt8;
        tens = 4'd0;
        while (tmp_cnt >= 8'd10) begin
            tmp_cnt = tmp_cnt - 8'd10;
            tens = tens + 1;
        end
        ones = tmp_cnt[3:0];

        if(key_down) begin
            case(disp_ascii[7:4])
                4'h0: s3=7'b0000001; 4'h1: s3=7'b1001111; 4'h2: s3=7'b0010010; 4'h3: s3=7'b0000110;
                4'h4: s3=7'b1001100; 4'h5: s3=7'b0100100; 4'h6: s3=7'b0100000; 4'h7: s3=7'b0001111;
                4'h8: s3=7'b0000000; 4'h9: s3=7'b0001100; 4'hA: s3=7'b0001000; 4'hB: s3=7'b1100000;
                4'hC: s3=7'b0110001; 4'hD: s3=7'b1000010; 4'hE: s3=7'b0110000; 4'hF: s3=7'b0111000;
            endcase
            case(disp_ascii[3:0])
                4'h0: s2=7'b0000001; 4'h1: s2=7'b1001111; 4'h2: s2=7'b0010010; 4'h3: s2=7'b0000110;
                4'h4: s2=7'b1001100; 4'h5: s2=7'b0100100; 4'h6: s2=7'b0100000; 4'h7: s2=7'b0001111;
                4'h8: s2=7'b0000000; 4'h9: s2=7'b0001100; 4'hA: s2=7'b0001000; 4'hB: s2=7'b1100000;
                4'hC: s2=7'b0110001; 4'hD: s2=7'b1000010; 4'hE: s2=7'b0110000; 4'hF: s2=7'b0111000;
            endcase
            case(disp_scancode[7:4])
                4'h0: s1=7'b0000001; 4'h1: s1=7'b1001111; 4'h2: s1=7'b0010010; 4'h3: s1=7'b0000110;
                4'h4: s1=7'b1001100; 4'h5: s1=7'b0100100; 4'h6: s1=7'b0100000; 4'h7: s1=7'b0001111;
                4'h8: s1=7'b0000000; 4'h9: s1=7'b0001100; 4'hA: s1=7'b0001000; 4'hB: s1=7'b1100000;
                4'hC: s1=7'b0110001; 4'hD: s1=7'b1000010; 4'hE: s1=7'b0110000; 4'hF: s1=7'b0111000;
            endcase
            case(disp_scancode[3:0])
                4'h0: s0=7'b0000001; 4'h1: s0=7'b1001111; 4'h2: s0=7'b0010010; 4'h3: s0=7'b0000110;
                4'h4: s0=7'b1001100; 4'h5: s0=7'b0100100; 4'h6: s0=7'b0100000; 4'h7: s0=7'b0001111;
                4'h8: s0=7'b0000000; 4'h9: s0=7'b0001100; 4'hA: s0=7'b0001000; 4'hB: s0=7'b1100000;
                4'hC: s0=7'b0110001; 4'hD: s0=7'b1000010; 4'hE: s0=7'b0110000; 4'hF: s0=7'b0111000;
            endcase
        end else begin
            s3=7'b1111111; s2=7'b1111111; s1=7'b1111111; s0=7'b1111111;
        end
        case(ones)
            4'd0: s4=7'b0000001; 4'd1: s4=7'b1001111; 4'd2: s4=7'b0010010; 4'd3: s4=7'b0000110;
            4'd4: s4=7'b1001100; 4'd5: s4=7'b0100100; 4'd6: s4=7'b0100000; 4'd7: s4=7'b0001111;
            4'd8: s4=7'b0000000; 4'd9: s4=7'b0001100;  default: s4=7'b1111111;
        endcase
        case(tens)
            4'd0: s5=7'b0000001; 4'd1: s5=7'b1001111; 4'd2: s5=7'b0010010; 4'd3: s5=7'b0000110;
            4'd4: s5=7'b1001100; 4'd5: s5=7'b0100100; 4'd6: s5=7'b0100000; 4'd7: s5=7'b0001111;
            4'd8: s5=7'b0000000; 4'd9: s5=7'b0001100;  default: s5=7'b1111111;
        endcase
        s6=7'b1111111; s7=7'b1111111;
    end

    //主时序FSM：全部跳转和寄存器
    always @(posedge clk or negedge rstn) begin
        if (!rstn) begin
            state          <= IDLE;
            key_held       <= 1'b0;
            last_make_code <= 8'h00;
            last_make_ext  <= 1'b0;
            press_count    <= 16'd0;
            disp_ascii     <= 8'h00;
            disp_scancode  <= 8'h00;
            key_down       <= 1'b0;
        end else if (rx_valid) begin
            //状态转移和输出全部在时序块
            case(state)
                IDLE: begin
                    if(rx_byte == 8'hE0)
                        state <= E0;
                    else if(rx_byte == 8'hF0) begin
                        key_down      <= 1'b0;
                        disp_ascii    <= 8'h00;
                        disp_scancode <= 8'h00;
                        key_held      <= 1'b0;
                        state         <= F0;
                    end else if(!key_held) begin
                        case(rx_byte)
                            8'h1C: disp_ascii <= 8'h41; 8'h32: disp_ascii <= 8'h42; 8'h21: disp_ascii <= 8'h43; 8'h23: disp_ascii <= 8'h44;
                            8'h24: disp_ascii <= 8'h45; 8'h2B: disp_ascii <= 8'h46; 8'h34: disp_ascii <= 8'h47; 8'h33: disp_ascii <= 8'h48;
                            8'h43: disp_ascii <= 8'h49; 8'h3B: disp_ascii <= 8'h4A; 8'h42: disp_ascii <= 8'h4B; 8'h4B: disp_ascii <= 8'h4C;
                            8'h3A: disp_ascii <= 8'h4D; 8'h31: disp_ascii <= 8'h4E; 8'h44: disp_ascii <= 8'h4F; 8'h4D: disp_ascii <= 8'h50;
                            8'h15: disp_ascii <= 8'h51; 8'h2D: disp_ascii <= 8'h52; 8'h1B: disp_ascii <= 8'h53; 8'h2C: disp_ascii <= 8'h54;
                            8'h3C: disp_ascii <= 8'h55; 8'h2A: disp_ascii <= 8'h56; 8'h1D: disp_ascii <= 8'h57; 8'h22: disp_ascii <= 8'h58;
                            8'h35: disp_ascii <= 8'h59; 8'h1A: disp_ascii <= 8'h5A; 8'h16: disp_ascii <= 8'h31; 8'h1E: disp_ascii <= 8'h32;
                            8'h26: disp_ascii <= 8'h33; 8'h25: disp_ascii <= 8'h34; 8'h2E: disp_ascii <= 8'h35; 8'h36: disp_ascii <= 8'h36;
                            8'h3D: disp_ascii <= 8'h37; 8'h3E: disp_ascii <= 8'h38; 8'h46: disp_ascii <= 8'h39; 8'h45: disp_ascii <= 8'h30;
                            8'h4E: disp_ascii <= 8'h2D; 8'h55: disp_ascii <= 8'h3D; 8'h54: disp_ascii <= 8'h5B; 8'h5B: disp_ascii <= 8'h5D;
                            8'h41: disp_ascii <= 8'h2C; 8'h49: disp_ascii <= 8'h2E; 8'h4A: disp_ascii <= 8'h2F; 8'h5D: disp_ascii <= 8'h5C;
                            8'h4C: disp_ascii <= 8'h3B; 8'h52: disp_ascii <= 8'h27; 8'h0E: disp_ascii <= 8'h60; default: disp_ascii <= 8'h00;
                        endcase
                        disp_scancode <= rx_byte;
                        key_down      <= 1'b1;
                        key_held      <= 1'b1;
                        last_make_code<= rx_byte;
                        last_make_ext <= 1'b0;
                        state         <= IDLE;
                    end else state <= IDLE;
                end
                E0: begin
                    if(rx_byte == 8'hF0) begin
                        key_down      <= 1'b0;
                        disp_ascii    <= 8'h00;
                        disp_scancode <= 8'h00;
                        key_held      <= 1'b0;
                        state         <= E0_F0;
                    end else if(!key_held) begin
                        case(rx_byte)
                            8'h75: disp_ascii <= 8'h5E; 8'h72: disp_ascii <= 8'h76;
                            8'h6B: disp_ascii <= 8'h3C; 8'h74: disp_ascii <= 8'h3E; default: disp_ascii <= 8'h00;
                        endcase
                        disp_scancode <= rx_byte;
                        key_down      <= 1'b1;
                        key_held      <= 1'b1;
                        last_make_code<= rx_byte;
                        last_make_ext <= 1'b1;
                        state         <= IDLE;
                    end else state <= IDLE;
                end
                F0: begin
                    if(last_make_code == rx_byte && last_make_ext == 1'b0)
                        press_count <= press_count + 1;
                    state <= IDLE;
                end
                E0_F0: begin
                    if(last_make_code == rx_byte && last_make_ext == 1'b1)
                        press_count <= press_count + 1;
                    state <= IDLE;
                end
                default: state <= IDLE;
            endcase
        end
    end

    //3. 数码管输出
    always @(posedge clk or negedge rstn) begin
        if (!rstn) begin
            seg0 <= 7'b1111111; seg1 <= 7'b1111111; seg2 <= 7'b1111111; seg3 <= 7'b1111111;
            seg4 <= 7'b1111111; seg5 <= 7'b1111111; seg6 <= 7'b1111111; seg7 <= 7'b1111111;
            led  <= 8'b0;
        end else begin
            seg0 <= s0; seg1 <= s1; seg2 <= s2; seg3 <= s3;
            seg4 <= s4; seg5 <= s5; seg6 <= s6; seg7 <= s7;
            led  <= {6'b0, key_down, rx_valid};
        end
    end
endmodule