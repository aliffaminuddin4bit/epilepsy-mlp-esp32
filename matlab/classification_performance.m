% classification_performance.m
% Standalone MATLAB analysis script for ESP32 Classification Performance.
%
% This script evaluates the classification performance of the ESP32 implementation
% by comparing the Ground Truth labels (from GroundTruth.csv) with prediction results
% (from OUTPUT_6_ESP32.csv). It generates detailed comparative logs, a confusion matrix,
% per-class and macro metrics (Accuracy, Precision, Recall, F1-score), and visualizes
% the results using a professional confusion matrix heatmap.
%
% Clean environment and start execution timer
clc;
clear;
close all;
tic; % Start script execution timer

%% STEP 1: Initialization
fprintf('=========================================\n');
fprintf('ESP32 Classification Performance Analysis\n');
fprintf('=========================================\n');

% Define folders and files
resultsDir = 'Results';
gtFile = 'GroundTruth.csv';
predFile = 'OUTPUT_6_ESP32.csv';

% Automatically create the Results folder if it does not already exist
if ~exist(resultsDir, 'dir')
    mkdir(resultsDir);
    fprintf('Created results directory: %s/\n', resultsDir);
end


%% STEP 2: Read and Verify GroundTruth.csv
fprintf('\n=========================================\n');
fprintf('Step 2: Reading and Verifying GroundTruth.csv\n');
fprintf('=========================================\n');

if ~isfile(gtFile)
    error('Error: Ground truth file "%s" not found in the current directory.', gtFile);
end

try
    gtData = readtable(gtFile);
    fprintf('Successfully loaded ground truth data: %s\n', gtFile);
catch ME
    error('Error: Reading ground truth file failed. %s', ME.message);
end

% Verify required columns exist
requiredGtCols = {'Sample', 'GroundTruth'};
gtColsExist = all(ismember(requiredGtCols, gtData.Properties.VariableNames));
if ~gtColsExist
    error('Error: GroundTruth.csv does not contain the required columns ("Sample", "GroundTruth").');
else
    fprintf('Verification passed: GroundTruth.csv has all required columns.\n');
end


%% STEP 3: Read and Verify OUTPUT_6_ESP32.csv
fprintf('\n=========================================\n');
fprintf('Step 3: Reading and Verifying Predictions (ESP32)\n');
fprintf('=========================================\n');

if ~isfile(predFile)
    error('Error: Prediction file "%s" not found in the current directory.', predFile);
end

try
    predData = readtable(predFile);
    fprintf('Successfully loaded prediction data: %s\n', predFile);
catch ME
    error('Error: Reading prediction file failed. %s', ME.message);
end

% Automatically detect the prediction column
varNames = predData.Properties.VariableNames;
predColName = '';
expectedValues = {'Z1', 'Z2', 'Z3', 'Z4', 'Z5'};

% Strategy 1: Look for exact case-insensitive match named "Prediction"
for i = 1:length(varNames)
    if strcmpi(varNames{i}, 'Prediction')
        predColName = varNames{i};
        break;
    end
end

% Strategy 2: Scan unique values if name mismatch occurs
if isempty(predColName)
    for i = 1:length(varNames)
        colData = string(predData.(varNames{i}));
        colDataClean = colData(colData ~= "");
        if ~isempty(colDataClean) && all(ismember(colDataClean, expectedValues))
            predColName = varNames{i};
            break;
        end
    end
end

if isempty(predColName)
    error('Error: Prediction column (containing values Z1 to Z5) could not be automatically detected in OUTPUT_6_ESP32.csv.');
else
    fprintf('Successfully detected prediction column: "%s"\n', predColName);
end


%% STEP 4: Verify Sample Alignment
fprintf('\n=========================================\n');
fprintf('Step 4: Verifying Sample Alignment\n');
fprintf('=========================================\n');

numGtSamples = height(gtData);
numPredSamples = height(predData);

% Verify sample count matches
if numGtSamples ~= numPredSamples
    error('Error: Sample count mismatch. GroundTruth has %d samples, but predictions have %d samples.', ...
        numGtSamples, numPredSamples);
else
    fprintf('Verification passed: Both datasets contain exactly %d samples.\n', numGtSamples);
end

% Verify Sample ID mapping aligns
if ismember('Sample', varNames)
    if ~isequal(gtData.Sample, predData.Sample)
        error('Error: Sample index alignment mismatch between GroundTruth and Predictions.');
    else
        fprintf('Verification passed: Sample IDs match and align perfectly between files.\n');
    end
end


%% STEP 5: Compare Ground Truth with Predictions
fprintf('\n=========================================\n');
fprintf('Step 5: Performing Detailed Prediction Comparison\n');
fprintf('=========================================\n');

gtLabels = string(gtData.GroundTruth);
predLabels = string(predData.(predColName));

status = strings(numGtSamples, 1);
for i = 1:numGtSamples
    if gtLabels(i) == predLabels(i)
        status(i) = "Correct";
    else
        status(i) = "Incorrect";
    end
end

% Create comparative table
vsTable = table(gtData.Sample, gtLabels, predLabels, status, ...
    'VariableNames', {'Sample', 'GroundTruth', 'Prediction', 'Status'});

% Export GroundTruth_vs_ESP32Prediction.csv
compareCsvPath = fullfile(resultsDir, 'GroundTruth_vs_ESP32Prediction.csv');
try
    writetable(vsTable, compareCsvPath);
    fprintf('Successfully exported comparison log: %s\n', compareCsvPath);
catch ME
    error('Error: Exporting comparative log failed. %s', ME.message);
end


%% STEP 6: Generate Confusion Matrix
fprintf('\n=========================================\n');
fprintf('Step 6: Generating Confusion Matrix\n');
fprintf('=========================================\n');

classes = {'Z1', 'Z2', 'Z3', 'Z4', 'Z5'};

% Calculate confusion matrix manually to avoid dependency on Statistics and Machine Learning Toolbox
C = zeros(5, 5);
for r = 1:5
    for c = 1:5
        C(r, c) = sum(gtLabels == classes{r} & predLabels == classes{c});
    end
end

% Display the matrix in the Command Window
fprintf('Confusion Matrix (Rows = Ground Truth, Cols = Predicted):\n\n');
fprintf('        Z1   Z2   Z3   Z4   Z5\n');
for i = 1:5
    fprintf('%s   ', classes{i});
    for j = 1:5
        fprintf('%4d ', C(i, j));
    end
    fprintf('\n');
end
fprintf('\n');

% Format as a table for CSV export
cmTable = array2table(C, 'VariableNames', classes);
cmTable = [table(classes', 'VariableNames', {'GroundTruth'}), cmTable];

% Export confusion matrix to CSV
cmCsvPath = fullfile(resultsDir, 'Confusion_Matrix_ESP32.csv');
try
    writetable(cmTable, cmCsvPath);
    fprintf('Successfully exported confusion matrix: %s\n', cmCsvPath);
catch ME
    error('Error: Exporting confusion matrix CSV failed. %s', ME.message);
end


%% STEP 7: Visualize Confusion Matrix
fprintf('\n=========================================\n');
fprintf('Step 7: Creating Confusion Matrix Visualization\n');
fprintf('=========================================\n');

cmPngPath = fullfile(resultsDir, 'Confusion_Matrix_ESP32.png');

try
    figCM = figure('Visible', 'off');
    
    % Enforce class category ordering for categorical representation
    gtCat = categorical(gtLabels, classes);
    predCat = categorical(predLabels, classes);
    
    % Attempt to build visualization with multiple fallbacks
    try
        % Try using confusionchart (requires Statistics/Deep Learning Toolbox license)
        cc = confusionchart(gtCat, predCat, ...
            'Title', 'Confusion Matrix', ...
            'RowSummary', 'none', ...
            'ColumnSummary', 'none');
        cc.XLabel = 'Predicted Class';
        cc.YLabel = 'Ground Truth';
        cc.FontSize = 12;
    catch
        try
            % Fallback 1: Heatmap (Standard MATLAB, no toolboxes required)
            h = heatmap(classes, classes, C);
            h.Title = 'Confusion Matrix';
            h.XLabel = 'Predicted Class';
            h.YLabel = 'Ground Truth';
            h.FontSize = 12;
            colormap(sky);
        catch
            % Fallback 2: Basic imagesc and text overlay (fully native MATLAB)
            imagesc(C);
            colormap(sky);
            colorbar;
            set(gca, 'XTick', 1:5, 'XTickLabel', classes);
            set(gca, 'YTick', 1:5, 'YTickLabel', classes);
            title('Confusion Matrix', 'FontSize', 14, 'FontWeight', 'bold');
            xlabel('Predicted Class', 'FontSize', 12, 'FontWeight', 'bold');
            ylabel('Ground Truth', 'FontSize', 12, 'FontWeight', 'bold');
            
            % Add count labels inside each cell
            for r = 1:5
                for c = 1:5
                    text(c, r, num2str(C(r, c)), ...
                        'HorizontalAlignment', 'center', ...
                        'VerticalAlignment', 'middle', ...
                        'FontSize', 12, ...
                        'FontWeight', 'bold');
                end
            end
        end
    end
    
    % Export with 300 dpi resolution
    exportgraphics(figCM, cmPngPath, 'Resolution', 300);
    close(figCM);
    fprintf('Successfully exported confusion chart image: %s\n', cmPngPath);
catch ME
    fprintf('Warning: Visualizing confusion matrix failed. %s\n', ME.message);
end


%% STEP 8: Calculate Overall Accuracy
fprintf('\n=========================================\n');
fprintf('Step 8: Calculating Overall Accuracy\n');
fprintf('=========================================\n');

totalSamples = numGtSamples;
correctPredictions = sum(status == "Correct");
incorrectPredictions = totalSamples - correctPredictions;
overallAccuracy = (correctPredictions / totalSamples) * 100;

fprintf('Overall Accuracy: %.2f %%\n', overallAccuracy);


%% STEP 9: Calculate Precision, Recall, and F1-score
fprintf('\n=========================================\n');
fprintf('Step 9: Calculating Class-specific and Macro Metrics\n');
fprintf('=========================================\n');

precision = zeros(5, 1);
recall = zeros(5, 1);
f1 = zeros(5, 1);

for i = 1:5
    tp = C(i, i);
    fp = sum(C(:, i)) - tp;
    fn = sum(C(i, :)) - tp;
    
    % Precision = TP / (TP + FP)
    if (tp + fp) > 0
        precision(i) = tp / (tp + fp);
    else
        precision(i) = 0;
    end
    
    % Recall = TP / (TP + FN)
    if (tp + fn) > 0
        recall(i) = tp / (tp + fn);
    else
        recall(i) = 0;
    end
    
    % F1-score = 2 * (Precision * Recall) / (Precision + Recall)
    if (precision(i) + recall(i)) > 0
        f1(i) = 2 * (precision(i) * recall(i)) / (precision(i) + recall(i));
    else
        f1(i) = 0;
    end
end

% Macro-averaged metrics
macroPrecision = mean(precision);
macroRecall = mean(recall);
macroF1 = mean(f1);

% Print per-class metrics to console
for i = 1:5
    fprintf('Class %s -> Precision: %.2f %%, Recall: %.2f %%, F1-score: %.2f %%\n', ...
        classes{i}, precision(i)*100, recall(i)*100, f1(i)*100);
end
fprintf('Macro averages -> Precision: %.2f %%, Recall: %.2f %%, F1-score: %.2f %%\n', ...
    macroPrecision*100, macroRecall*100, macroF1*100);


%% STEP 10: Export Classification_Metrics_ESP32.csv
fprintf('\n=========================================\n');
fprintf('Step 10: Exporting Classification Metrics CSV (ESP32)\n');
fprintf('=========================================\n');

metricCsvPath = fullfile(resultsDir, 'Classification_Metrics_ESP32.csv');
try
    fid = fopen(metricCsvPath, 'w');
    if fid == -1
        error('Cannot open file %s for writing.', metricCsvPath);
    end
    
    % Write overall and macro metrics
    fprintf(fid, 'Metric,Value\n');
    fprintf(fid, 'Overall Accuracy,%.2f %%\n', overallAccuracy);
    fprintf(fid, 'Macro Precision,%.2f %%\n', macroPrecision * 100);
    fprintf(fid, 'Macro Recall,%.2f %%\n', macroRecall * 100);
    fprintf(fid, 'Macro F1-score,%.2f %%\n', macroF1 * 100);
    
    % Write empty row
    fprintf(fid, '\n');
    
    % Write per-class metrics
    fprintf(fid, 'Class,Precision,Recall,F1-score\n');
    for k = 1:5
        fprintf(fid, '%s,%.2f %%,%.2f %%,%.2f %%\n', ...
            classes{k}, precision(k)*100, recall(k)*100, f1(k)*100);
    end
    
    fclose(fid);
    fprintf('Successfully exported classification metrics: %s\n', metricCsvPath);
catch ME
    error('Error: Exporting metrics CSV failed. %s', ME.message);
end


%% STEP 11: Generate Classification_Report_ESP32.txt
fprintf('\n=========================================\n');
fprintf('Step 11: Generating Classification Performance Report (ESP32)\n');
fprintf('=========================================\n');

currentDateTime = datetime('now');
generatedDate = datestr(currentDateTime, 'dd-mmm-yyyy');
generatedTime = datestr(currentDateTime, 'HH:MM:SS');
elapsedTime = toc; % Measure script execution time using tic and toc

reportPath = fullfile(resultsDir, 'Classification_Report_ESP32.txt');
try
    fid = fopen(reportPath, 'w');
    if fid == -1
        error('Cannot open file %s for writing.', reportPath);
    end
    
    fprintf(fid, '=========================================\n');
    fprintf(fid, 'Classification Performance Report (ESP32)\n');
    fprintf(fid, '=========================================\n');
    fprintf(fid, 'Input Files:\n');
    fprintf(fid, '  Ground Truth : %s\n', gtFile);
    fprintf(fid, '  Predictions  : %s\n', predFile);
    fprintf(fid, '-----------------------------------------\n');
    fprintf(fid, 'Total Samples         : %d\n', totalSamples);
    fprintf(fid, 'Correct Predictions   : %d\n', correctPredictions);
    fprintf(fid, 'Incorrect Predictions : %d\n', incorrectPredictions);
    fprintf(fid, '-----------------------------------------\n');
    fprintf(fid, 'Overall Accuracy      : %.2f %%\n', overallAccuracy);
    fprintf(fid, 'Macro Precision       : %.2f %%\n', macroPrecision * 100);
    fprintf(fid, 'Macro Recall          : %.2f %%\n', macroRecall * 100);
    fprintf(fid, 'Macro F1-score        : %.2f %%\n', macroF1 * 100);
    fprintf(fid, '-----------------------------------------\n');
    fprintf(fid, 'Per-Class Metrics:\n');
    for k = 1:5
        fprintf(fid, '  %s:\n', classes{k});
        fprintf(fid, '    Precision : %.2f %%\n', precision(k)*100);
        fprintf(fid, '    Recall    : %.2f %%\n', recall(k)*100);
        fprintf(fid, '    F1-score  : %.2f %%\n', f1(k)*100);
    end
    fprintf(fid, '-----------------------------------------\n');
    fprintf(fid, 'Generated Date : %s\n', generatedDate);
    fprintf(fid, 'Generated Time : %s\n', generatedTime);
    fprintf(fid, 'Execution Time : %.4f seconds\n', elapsedTime);
    fprintf(fid, '=========================================\n');
    
    fclose(fid);
    fprintf('Successfully generated text report: %s\n', reportPath);
catch ME
    error('Error: Exporting text report failed. %s', ME.message);
end


%% Display Command Window Output Summary
fprintf('\n=========================================\n');
fprintf('Classification Performance Completed\n');
fprintf('=========================================\n');
fprintf('Input Files:\n');
fprintf('  %s\n', gtFile);
fprintf('  %s\n', predFile);
fprintf('\n');
fprintf('%s created\n', compareCsvPath);
fprintf('%s created\n', cmCsvPath);
fprintf('%s created\n', cmPngPath);
fprintf('%s created\n', metricCsvPath);
fprintf('%s created\n', reportPath);
fprintf('\n');
fprintf('Total Samples         : %d\n', totalSamples);
fprintf('Correct Predictions   : %d\n', correctPredictions);
fprintf('Incorrect Predictions : %d\n', incorrectPredictions);
fprintf('Overall Accuracy      : %.2f %%\n', overallAccuracy);
fprintf('Macro Precision       : %.2f %%\n', macroPrecision * 100);
fprintf('Macro Recall          : %.2f %%\n', macroRecall * 100);
fprintf('Macro F1-score        : %.2f %%\n', macroF1 * 100);
fprintf('Execution Time        : %.4f seconds\n', elapsedTime);
fprintf('=========================================\n\n');
