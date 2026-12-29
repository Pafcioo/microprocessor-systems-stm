clc;

fprintf("FIR filter coef:\n");
fprintf("%ff, ", fliplr(lowpassfir1_Num));
fprintf("\n\n");

number_of_sections = size(lowpassiir1_Num, 1); % liczba WIERSZY, nie kolumn!
fprintf("#define IIR_NUM_STAGES %d\n", number_of_sections);
fprintf("float32_t iir_coeffs[5 * IIR_NUM_STAGES] = {\n");

for i = 1:number_of_sections
    b = lowpassiir1_Num(i, 1:3);
    fprintf("    %ff, %ff, %ff, %ff, %ff,\n", ...
        b(1), b(2), b(3), ...
        -lowpassiir1_Den(i, 2), ...
        -lowpassiir1_Den(i, 3));
end
fprintf("};\n");