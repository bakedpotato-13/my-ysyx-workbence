module top_keyboard(
    input  wire        clk,
    input  wire        rst,      // active-high reset
    input  wire        ps2_clk,
    input  wire        ps2_data,
    output wire [6:0]  seg0,
    output wire [6:0]  seg1,
    output wire [6:0]  seg2,
    output wire [6:0]  seg3,
    output wire [6:0]  seg4,
    output wire [6:0]  seg5,
    output wire [6:0]  seg6,
    output wire [6:0]  seg7,
    output wire [15:0] press_count,
    output wire [7:0]  disp_ascii,
    output wire [7:0]  disp_scancode,
    output wire        key_down,
    output wire [7:0]  led
);
    keyboard_display_core core (
        .clk(clk),
        .rstn(~rst), // convert active-high rst to active-low rstn
        .ps2_clk(ps2_clk),
        .ps2_data(ps2_data),
        .seg0(seg0),
        .seg1(seg1),
        .seg2(seg2),
        .seg3(seg3),
        .seg4(seg4),
        .seg5(seg5),
        .seg6(seg6),
        .seg7(seg7),
        .press_count(press_count),
        .disp_ascii(disp_ascii),
        .disp_scancode(disp_scancode),
        .key_down(key_down),
        .led(led)
    );
endmodule