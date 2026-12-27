namespace Lab2_CalcDateLocale
{
    partial class MainForm
    {
        /// <summary>
        /// Required designer variable.
        /// </summary>
        private System.ComponentModel.IContainer components = null;

        /// <summary>
        /// Clean up any resources being used.
        /// </summary>
        protected override void Dispose(bool disposing)
        {
            if (disposing && (components != null))
            {
                components.Dispose();
            }
            base.Dispose(disposing);
        }

        #region Windows Form Designer generated code

        /// <summary>
        /// Required method for Designer support - do not modify
        /// the contents of this method with the code editor.
        /// </summary>
        private void InitializeComponent()
        {
            this.grpNow = new System.Windows.Forms.GroupBox();
            this.txtNow = new System.Windows.Forms.TextBox();
            this.txtDays = new System.Windows.Forms.TextBox();
            this.btnCalc = new System.Windows.Forms.Button();
            this.grpResult = new System.Windows.Forms.GroupBox();
            this.txtResult = new System.Windows.Forms.TextBox();
            this.grpNow.SuspendLayout();
            this.grpResult.SuspendLayout();
            this.SuspendLayout();
            // 
            // grpNow
            // 
            this.grpNow.Controls.Add(this.txtNow);
            this.grpNow.Location = new System.Drawing.Point(8, 4);
            this.grpNow.Name = "grpNow";
            this.grpNow.Size = new System.Drawing.Size(224, 52);
            this.grpNow.TabIndex = 0;
            this.grpNow.TabStop = false;
            this.grpNow.Text = " Now ";
            // 
            // txtNow
            // 
            this.txtNow.Location = new System.Drawing.Point(12, 20);
            this.txtNow.Name = "txtNow";
            this.txtNow.ReadOnly = true;
            this.txtNow.Size = new System.Drawing.Size(200, 20);
            this.txtNow.TabIndex = 0;
            this.txtNow.TabStop = false;
            // 
            // txtDays
            // 
            this.txtDays.Location = new System.Drawing.Point(40, 68);
            this.txtDays.Name = "txtDays";
            this.txtDays.Size = new System.Drawing.Size(80, 20);
            this.txtDays.TabIndex = 1;
            // 
            // btnCalc
            // 
            this.btnCalc.Location = new System.Drawing.Point(130, 66);
            this.btnCalc.Name = "btnCalc";
            this.btnCalc.Size = new System.Drawing.Size(75, 23);
            this.btnCalc.TabIndex = 2;
            this.btnCalc.Text = "Calculate";
            this.btnCalc.UseVisualStyleBackColor = true;
            this.btnCalc.Click += new System.EventHandler(this.btnCalc_Click);
            // 
            // grpResult
            // 
            this.grpResult.Controls.Add(this.txtResult);
            this.grpResult.Location = new System.Drawing.Point(8, 100);
            this.grpResult.Name = "grpResult";
            this.grpResult.Size = new System.Drawing.Size(224, 52);
            this.grpResult.TabIndex = 3;
            this.grpResult.TabStop = false;
            this.grpResult.Text = " Result";
            // 
            // txtResult
            // 
            this.txtResult.Location = new System.Drawing.Point(12, 20);
            this.txtResult.Name = "txtResult";
            this.txtResult.ReadOnly = true;
            this.txtResult.Size = new System.Drawing.Size(200, 20);
            this.txtResult.TabIndex = 0;
            this.txtResult.TabStop = false;
            // 
            // MainForm
            // 
            this.AcceptButton = this.btnCalc;
            this.AutoScaleDimensions = new System.Drawing.SizeF(6F, 13F);
            this.AutoScaleMode = System.Windows.Forms.AutoScaleMode.Font;
            this.ClientSize = new System.Drawing.Size(240, 160);
            this.Controls.Add(this.grpResult);
            this.Controls.Add(this.btnCalc);
            this.Controls.Add(this.txtDays);
            this.Controls.Add(this.grpNow);
            this.FormBorderStyle = System.Windows.Forms.FormBorderStyle.FixedDialog;
            this.KeyPreview = true;
            this.MaximizeBox = false;
            this.MinimizeBox = false;
            this.Name = "MainForm";
            this.StartPosition = System.Windows.Forms.FormStartPosition.CenterScreen;
            this.Text = " Date calculater";
            this.Load += new System.EventHandler(this.MainForm_Load);
            this.KeyDown += new System.Windows.Forms.KeyEventHandler(this.MainForm_KeyDown);
            this.grpNow.ResumeLayout(false);
            this.grpNow.PerformLayout();
            this.grpResult.ResumeLayout(false);
            this.grpResult.PerformLayout();
            this.ResumeLayout(false);
            this.PerformLayout();

        }

        #endregion

        private System.Windows.Forms.GroupBox grpNow;
        private System.Windows.Forms.TextBox txtNow;
        private System.Windows.Forms.TextBox txtDays;
        private System.Windows.Forms.Button btnCalc;
        private System.Windows.Forms.GroupBox grpResult;
        private System.Windows.Forms.TextBox txtResult;
    }
}
