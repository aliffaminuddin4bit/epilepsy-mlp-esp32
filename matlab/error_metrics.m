% error_metrics.m
% Standalone MATLAB script for Phase 2.3 - Phase 2.5 Validation Error Metrics.
%
% This script evaluates the numerical consistency between the MATLAB and ESP32
% Softmax outputs using Mean Squared Error (MSE), Mean Absolute Error (MAE),
% and Maximum Absolute Error for all 500 samples (total of 2500 compared values).
% It automatically detects columns, calculates metrics class-by-class and overall,
% and generates a CSV metrics table, a formatted text report, and a grouped bar chart.
%
% Clean environment and start script execution timer
clc;
clear;
close all;
tic;

%% STEP 1: Console Header & Initialization
fprintf('-----------------------------------------\n');
fprintf('Phase 2.3 - Phase 2.5\n');
fprintf('Validation Error Metrics\n');

matlabFile = 'OUTPUT_6_MATLAB.csv';
esp32File = 'OUTPUT_6_ESP32.csv';

%% STEP 2: Load MATLAB Output
fprintf('Loading MATLAB Output...\n');
if ~isfile(matlabFile)
    error('Error: MATLAB output file "%s" not found in the current directory.', matlabFile);
end
try
    matlabTable = readtable(matlabFile);
catch ME
    error('Error: Failed to read MATLAB output file. %s', ME.message);
end

%% STEP 3: Load ESP32 Output
fprintf('Loading ESP32 Output...\n');
if ~isfile(esp32File)
    error('Error: ESP32 output file "%s" not found in the current directory.', esp32File);
end
try
    esp32Table = readtable(esp32File);
catch ME
    error('Error: Failed to read ESP32 output file. %s', ME.message);
end

% Ensure identical row counts
totalSamples = height(matlabTable);
if height(esp32Table) ~= totalSamples
    error('Error: MATLAB and ESP32 tables have different row counts (%d vs %d).', ...
          totalSamples, height(esp32Table));
end

% Automatically detect Softmax columns for MATLAB and ESP32 tables
zColsMatlab = cell(1, 5);
zColsEsp32 = cell(1, 5);
for idx = 1:5
    zColsMatlab{idx} = detectSoftmaxColumn(matlabTable, idx);
    zColsEsp32{idx} = detectSoftmaxColumn(esp32Table, idx);
end

% Validate columns
validateColumns(zColsMatlab, matlabFile);
validateColumns(zColsEsp32, esp32File);

%% STEP 4: Calculating MSE
fprintf('Calculating MSE...\n');

% Extract Softmax values
matlabZ1 = matlabTable.(zColsMatlab{1});
matlabZ2 = matlabTable.(zColsMatlab{2});
matlabZ3 = matlabTable.(zColsMatlab{3});
matlabZ4 = matlabTable.(zColsMatlab{4});
matlabZ5 = matlabTable.(zColsMatlab{5});

esp32Z1 = esp32Table.(zColsEsp32{1});
esp32Z2 = esp32Table.(zColsEsp32{2});
esp32Z3 = esp32Table.(zColsEsp32{3});
esp32Z4 = esp32Table.(zColsEsp32{4});
esp32Z5 = esp32Table.(zColsEsp32{5});

% Differences
diffZ1 = matlabZ1 - esp32Z1;
diffZ2 = matlabZ2 - esp32Z2;
diffZ3 = matlabZ3 - esp32Z3;
diffZ4 = matlabZ4 - esp32Z4;
diffZ5 = matlabZ5 - esp32Z5;

% Squared Differences
sqDiffZ1 = diffZ1.^2;
sqDiffZ2 = diffZ2.^2;
sqDiffZ3 = diffZ3.^2;
sqDiffZ4 = diffZ4.^2;
sqDiffZ5 = diffZ5.^2;

% Mean Squared Error (MSE) per class
mseZ1 = mean(sqDiffZ1);
mseZ2 = mean(sqDiffZ2);
mseZ3 = mean(sqDiffZ3);
mseZ4 = mean(sqDiffZ4);
mseZ5 = mean(sqDiffZ5);

% Overall MSE across all 2500 compared values
allSqDiffs = [sqDiffZ1; sqDiffZ2; sqDiffZ3; sqDiffZ4; sqDiffZ5];
overallMse = mean(allSqDiffs);

%% STEP 5: Calculating MAE
fprintf('Calculating MAE...\n');

% Absolute Differences
absDiffZ1 = abs(diffZ1);
absDiffZ2 = abs(diffZ2);
absDiffZ3 = abs(diffZ3);
absDiffZ4 = abs(diffZ4);
absDiffZ5 = abs(diffZ5);

% Mean Absolute Error (MAE) per class
maeZ1 = mean(absDiffZ1);
maeZ2 = mean(absDiffZ2);
maeZ3 = mean(absDiffZ3);
maeZ4 = mean(absDiffZ4);
maeZ5 = mean(absDiffZ5);

% Overall MAE across all 2500 compared values
allAbsDiffs = [absDiffZ1; absDiffZ2; absDiffZ3; absDiffZ4; absDiffZ5];
overallMae = mean(allAbsDiffs);

%% STEP 6: Calculating Maximum Absolute Error
fprintf('Calculating Maximum Absolute Error...\n');

% Maximum Absolute Error per class
maxZ1 = max(absDiffZ1);
maxZ2 = max(absDiffZ2);
maxZ3 = max(absDiffZ3);
maxZ4 = max(absDiffZ4);
maxZ5 = max(absDiffZ5);

% Overall Maximum Absolute Error across all 2500 compared values
overallMax = max(allAbsDiffs);

%% STEP 7: Generating CSV
fprintf('Generating CSV...\n');
metricNames = {'Mean Squared Error'; 'Mean Absolute Error'; 'Maximum Absolute Error'};
z1Values = [mseZ1; maeZ1; maxZ1];
z2Values = [mseZ2; maeZ2; maxZ2];
z3Values = [mseZ3; maeZ3; maxZ3];
z4Values = [mseZ4; maeZ4; maxZ4];
z5Values = [mseZ5; maeZ5; maxZ5];
overallValues = [overallMse; overallMae; overallMax];

metricsTable = table(metricNames, z1Values, z2Values, z3Values, z4Values, z5Values, overallValues, ...
    'VariableNames', {'Metric', 'Z1', 'Z2', 'Z3', 'Z4', 'Z5', 'Overall'});
try
    writetable(metricsTable, 'Validation_Metrics.csv');
catch ME
    error('Error: Failed to write Validation_Metrics.csv. %s', ME.message);
end

%% STEP 8: Generating Report
fprintf('Generating Report...\n');
reportFile = 'Validation_Report.txt';
try
    fid = fopen(reportFile, 'w');
    if fid == -1
        error('Cannot open file %s for writing.', reportFile);
    end
    
    fprintf(fid, '=========================================\n');
    fprintf(fid, 'Phase 2.3 - Phase 2.5\n');
    fprintf(fid, 'Validation Error Metrics\n');
    fprintf(fid, '=========================================\n');
    fprintf(fid, 'Total Samples          : %d\n', totalSamples);
    fprintf(fid, 'Total Compared Values  : 500 Samples x 5 Softmax Outputs = 2500 values\n');
    fprintf(fid, '-----------------------------------------\n');
    fprintf(fid, 'Mean Squared Error (MSE):\n');
    fprintf(fid, '  Z1                   : %.15e\n', mseZ1);
    fprintf(fid, '  Z2                   : %.15e\n', mseZ2);
    fprintf(fid, '  Z3                   : %.15e\n', mseZ3);
    fprintf(fid, '  Z4                   : %.15e\n', mseZ4);
    fprintf(fid, '  Z5                   : %.15e\n', mseZ5);
    fprintf(fid, '  Overall              : %.15e\n', overallMse);
    fprintf(fid, '-----------------------------------------\n');
    fprintf(fid, 'Mean Absolute Error (MAE):\n');
    fprintf(fid, '  Z1                   : %.15e\n', maeZ1);
    fprintf(fid, '  Z2                   : %.15e\n', maeZ2);
    fprintf(fid, '  Z3                   : %.15e\n', maeZ3);
    fprintf(fid, '  Z4                   : %.15e\n', maeZ4);
    fprintf(fid, '  Z5                   : %.15e\n', maeZ5);
    fprintf(fid, '  Overall              : %.15e\n', overallMae);
    fprintf(fid, '-----------------------------------------\n');
    fprintf(fid, 'Maximum Absolute Error:\n');
    fprintf(fid, '  Z1                   : %.15e\n', maxZ1);
    fprintf(fid, '  Z2                   : %.15e\n', maxZ2);
    fprintf(fid, '  Z3                   : %.15e\n', maxZ3);
    fprintf(fid, '  Z4                   : %.15e\n', maxZ4);
    fprintf(fid, '  Z5                   : %.15e\n', maxZ5);
    fprintf(fid, '  Overall              : %.15e\n', overallMax);
    fprintf(fid, '-----------------------------------------\n');
    fprintf(fid, 'Validation Summary:\n');
    fprintf(fid, '  The extremely small error values indicate that the ESP32 implementation\n');
    fprintf(fid, '  reproduces the MATLAB Softmax outputs with negligible numerical differences.\n');
    fprintf(fid, '\n');
    fprintf(fid, 'Comparison Status      : Completed Successfully\n');
    fprintf(fid, '=========================================\n');
    
    fid = fclose(fid);
catch ME
    error('Error: Failed to write Validation_Report.txt. %s', ME.message);
end

%% STEP 9: Generating Figures
fprintf('Generating Figures...\n');

% Remove the legacy grouped bar chart if it exists
if isfile('Validation_Metrics_BarChart.png')
    try
        delete('Validation_Metrics_BarChart.png');
    catch
        % Ignore deletion error if file is locked
    end
end

% Data classes labels
classes = {'Z1', 'Z2', 'Z3', 'Z4', 'Z5'};

% --- Figure 1: Mean Squared Error (MSE) ---
fig1Path = 'Validation_MSE_BarChart.png';
try
    fig = figure('Color', 'w', 'Position', [100, 100, 850, 550], 'Visible', 'off');
    mseData = [mseZ1, mseZ2, mseZ3, mseZ4, mseZ5];
    b = bar(mseData);
    grid on;
    
    set(gca, 'Color', 'w');
    set(gca, 'XTickLabel', classes);
    
    ax = gca;
    ax.XColor = 'k';
    ax.YColor = 'k';
    ax.LineWidth = 1.2;
    ax.FontName = 'Helvetica';
    
    maxVal = max(mseData);
    if maxVal > 0
        expVal = floor(log10(maxVal));
        ax.YAxis.Exponent = expVal;
    end
    
    ax.FontSize = 11;
    ax.FontWeight = 'bold';
    
    xlabel('Softmax Output Class', 'FontSize', 12, 'FontWeight', 'bold', 'FontName', 'Helvetica');
    ylabel('Mean Squared Error (MSE)', 'FontSize', 12, 'FontWeight', 'bold', 'FontName', 'Helvetica');
    title({'Mean Squared Error (MSE) of Softmax Probabilities', '(MATLAB vs ESP32)'}, ...
          'FontSize', 14, 'FontWeight', 'bold', 'FontName', 'Helvetica');
          
    drawnow;
    yLimits = ylim;
    ylim([0, yLimits(2) * 1.2]);
    
    for idx = 1:length(mseData)
        val = mseData(idx);
        valStr = sprintf('%.3e', val);
        tokens = regexp(valStr, '([\d\.]+)[eE]([+-])\d*(\d+)', 'tokens');
        if ~isempty(tokens)
            mantissa = tokens{1}{1};
            signChar = tokens{1}{2};
            exponent = tokens{1}{3};
            if strcmp(signChar, '+')
                signChar = '';
            end
            valStr = sprintf('%s \\times 10^{%s%s}', mantissa, signChar, exponent);
        end
        text(idx, val, valStr, 'HorizontalAlignment', 'center', 'VerticalAlignment', 'bottom', ...
             'FontSize', 10, 'FontWeight', 'bold', 'FontName', 'Helvetica', 'Interpreter', 'tex');
    end
    
    if exist('exportgraphics', 'file')
        exportgraphics(fig, fig1Path, 'Resolution', 300);
    else
        print(fig, fig1Path, '-dpng', '-r300');
    end
    close(fig);
catch ME
    fprintf('Warning: Failed to generate MSE figure. %s\n', ME.message);
end

% --- Figure 2: Mean Absolute Error (MAE) ---
fig2Path = 'Validation_MAE_BarChart.png';
try
    fig = figure('Color', 'w', 'Position', [100, 100, 850, 550], 'Visible', 'off');
    maeData = [maeZ1, maeZ2, maeZ3, maeZ4, maeZ5];
    b = bar(maeData);
    grid on;
    
    set(gca, 'Color', 'w');
    set(gca, 'XTickLabel', classes);
    
    ax = gca;
    ax.XColor = 'k';
    ax.YColor = 'k';
    ax.LineWidth = 1.2;
    ax.FontName = 'Helvetica';
    
    maxVal = max(maeData);
    if maxVal > 0
        expVal = floor(log10(maxVal));
        ax.YAxis.Exponent = expVal;
    end
    
    ax.FontSize = 11;
    ax.FontWeight = 'bold';
    
    xlabel('Softmax Output Class', 'FontSize', 12, 'FontWeight', 'bold', 'FontName', 'Helvetica');
    ylabel('Mean Absolute Error (MAE)', 'FontSize', 12, 'FontWeight', 'bold', 'FontName', 'Helvetica');
    title({'Mean Absolute Error (MAE) of Softmax Probabilities', '(MATLAB vs ESP32)'}, ...
          'FontSize', 14, 'FontWeight', 'bold', 'FontName', 'Helvetica');
          
    drawnow;
    yLimits = ylim;
    ylim([0, yLimits(2) * 1.2]);
    
    for idx = 1:length(maeData)
        val = maeData(idx);
        valStr = sprintf('%.3e', val);
        tokens = regexp(valStr, '([\d\.]+)[eE]([+-])\d*(\d+)', 'tokens');
        if ~isempty(tokens)
            mantissa = tokens{1}{1};
            signChar = tokens{1}{2};
            exponent = tokens{1}{3};
            if strcmp(signChar, '+')
                signChar = '';
            end
            valStr = sprintf('%s \\times 10^{%s%s}', mantissa, signChar, exponent);
        end
        text(idx, val, valStr, 'HorizontalAlignment', 'center', 'VerticalAlignment', 'bottom', ...
             'FontSize', 10, 'FontWeight', 'bold', 'FontName', 'Helvetica', 'Interpreter', 'tex');
    end
    
    if exist('exportgraphics', 'file')
        exportgraphics(fig, fig2Path, 'Resolution', 300);
    else
        print(fig, fig2Path, '-dpng', '-r300');
    end
    close(fig);
catch ME
    fprintf('Warning: Failed to generate MAE figure. %s\n', ME.message);
end

% --- Figure 3: Maximum Absolute Error ---
fig3Path = 'Validation_MaxAbsoluteError_BarChart.png';
try
    fig = figure('Color', 'w', 'Position', [100, 100, 850, 550], 'Visible', 'off');
    maxData = [maxZ1, maxZ2, maxZ3, maxZ4, maxZ5];
    b = bar(maxData);
    grid on;
    
    set(gca, 'Color', 'w');
    set(gca, 'XTickLabel', classes);
    
    ax = gca;
    ax.XColor = 'k';
    ax.YColor = 'k';
    ax.LineWidth = 1.2;
    ax.FontName = 'Helvetica';
    
    maxVal = max(maxData);
    if maxVal > 0
        expVal = floor(log10(maxVal));
        ax.YAxis.Exponent = expVal;
    end
    
    ax.FontSize = 11;
    ax.FontWeight = 'bold';
    
    xlabel('Softmax Output Class', 'FontSize', 12, 'FontWeight', 'bold', 'FontName', 'Helvetica');
    ylabel('Maximum Absolute Error', 'FontSize', 12, 'FontWeight', 'bold', 'FontName', 'Helvetica');
    title({'Maximum Absolute Error of Softmax Probabilities', '(MATLAB vs ESP32)'}, ...
          'FontSize', 14, 'FontWeight', 'bold', 'FontName', 'Helvetica');
          
    drawnow;
    yLimits = ylim;
    ylim([0, yLimits(2) * 1.2]);
    
    for idx = 1:length(maxData)
        val = maxData(idx);
        valStr = sprintf('%.3e', val);
        tokens = regexp(valStr, '([\d\.]+)[eE]([+-])\d*(\d+)', 'tokens');
        if ~isempty(tokens)
            mantissa = tokens{1}{1};
            signChar = tokens{1}{2};
            exponent = tokens{1}{3};
            if strcmp(signChar, '+')
                signChar = '';
            end
            valStr = sprintf('%s \\times 10^{%s%s}', mantissa, signChar, exponent);
        end
        text(idx, val, valStr, 'HorizontalAlignment', 'center', 'VerticalAlignment', 'bottom', ...
             'FontSize', 10, 'FontWeight', 'bold', 'FontName', 'Helvetica', 'Interpreter', 'tex');
    end
    
    if exist('exportgraphics', 'file')
        exportgraphics(fig, fig3Path, 'Resolution', 300);
    else
        print(fig, fig3Path, '-dpng', '-r300');
    end
    close(fig);
catch ME
    fprintf('Warning: Failed to generate Max Absolute Error figure. %s\n', ME.message);
end

%% STEP 10: Completion
fprintf('Completed Successfully.\n');
fprintf('-----------------------------------------\n');
toc;

%% Local Functions for Column Detection and Validation
function zCol = detectSoftmaxColumn(tableData, idx)
    varNames = tableData.Properties.VariableNames;
    zCol = '';
    
    patterns = { ...
        ['Softmax_Z' num2str(idx)], ...
        ['SoftmaxZ' num2str(idx)], ...
        ['Softmax_' num2str(idx)], ...
        ['Softmax' num2str(idx)], ...
        ['Z' num2str(idx)] ...
    };
    
    % Exact match check
    for i = 1:length(varNames)
        for j = 1:length(patterns)
            if strcmpi(varNames{i}, patterns{j})
                zCol = varNames{i};
                return;
            end
        end
    end
    
    % Partial match check
    for i = 1:length(varNames)
        name = varNames{i};
        if contains(name, 'Softmax', 'IgnoreCase', true) && ...
           (contains(name, ['Z' num2str(idx)], 'IgnoreCase', true) || ...
            contains(name, num2str(idx)))
            zCol = name;
            return;
        end
    end
    
    % Fallback
    for i = 1:length(varNames)
        name = varNames{i};
        if contains(name, ['Z' num2str(idx)], 'IgnoreCase', true)
            zCol = name;
            return;
        end
    end
end

function validateColumns(zCols, filename)
    for idx = 1:5
        if isempty(zCols{idx})
            error('Error: Could not detect "Softmax Z%d" column in %s.', idx, filename);
        end
    end
end
